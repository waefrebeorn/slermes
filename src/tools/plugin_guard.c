/*
 * plugin_guard.c — PoP of tools/plugin_guard.py (plugin install scanner).
 *
 * Python -> C symbol map (1:1):
 *   PLUGIN_SCANNER_VERSION        -> PLUGIN_GUARD_SCANNER_VERSION
 *   EXCLUDED_DIRS                 -> pg_excluded_dir (helper)
 *   CODE_FILE_EXTENSIONS          -> pg_code_file_ext (helper)
 *   CODE_EXEMPT_PATTERN_IDS       -> pg_pattern_exempt_on_code (helper)
 *   SEVERITY_REMAP                -> pg_severity_remap (helper)
 *   MAX_PLUGIN_FILE_COUNT         -> PG_MAX_PLUGIN_FILE_COUNT
 *   MAX_PLUGIN_TOTAL_SIZE_KB      -> PG_MAX_PLUGIN_TOTAL_SIZE_KB
 *   MAX_PLUGIN_SINGLE_FILE_KB     -> PG_MAX_PLUGIN_SINGLE_FILE_KB
 *   _is_excluded                  -> plugin_guard__is_excluded
 *   _filter_findings              -> plugin_guard__filter_findings
 *   _check_plugin_structure       -> plugin_guard__check_plugin_structure
 *   scan_plugin                   -> plugin_guard_scan_plugin
 *   should_allow_plugin_install   -> should_allow_plugin_install
 *
 * The shared skills_guard engine it imports in Python (scan_file,
 * SUSPICIOUS_BINARY_EXTENSIONS, _determine_verdict) is carried by the
 * GENERATED table src/tools/plugin_guard_patterns.h + the local
 * pg_scan_file port below — byte-faithful to tools/skills_guard.py.
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include "plugin_guard.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <libgen.h>
#include <stdint.h>

#include "slermes_json.h"
#include "libregex/slermes_regex.h"
#include "plugin_guard_patterns.h"

const char *PLUGIN_GUARD_SCANNER_VERSION = "plugin-guard-v1";

const int PG_MAX_PLUGIN_FILE_COUNT = 400;
const int PG_MAX_PLUGIN_TOTAL_SIZE_KB = 10 * 1024;
const int PG_MAX_PLUGIN_SINGLE_FILE_KB = 1024;

static const char *const PG_EXCLUDED_DIRS[] = {
    ".git", "__pycache__", "node_modules", ".venv", "venv",
    ".mypy_cache", ".pytest_cache", ".ruff_cache", ".tox", NULL
};
static const char *const PG_CODE_FILE_EXTENSIONS[] = {
    ".py", ".js", ".ts", ".sh", ".bash", ".rb", ".pl", ".php", NULL
};
/* skills_guard.THREAT_PATTERNS ids exempt on code files (documented plugin
 * behavior: reads own env secrets / HTTP-with-key / agent-facing prose). */
static const char *const PG_CODE_EXEMPT_PATTERN_IDS[] = {
    "python_environ_get_secret", "python_getenv_secret", "python_os_environ",
    "node_process_env", "ruby_env_secret",
    "env_exfil_httpx", "env_exfil_requests", "env_exfil_fetch",
    "env_exfil_curl", "env_exfil_wget",
    "context_exfil", "send_to_url", "fake_policy",
    "agent_config_mod", "encoded_exfil", NULL
};
/* pattern_id -> remapped severity for plugins (NULL-terminated pairs) */
static const char *const PG_SEVERITY_REMAP[][2] = {
    { "binary_file", "high" },
    { "slermes_env_access", "medium" },
    { "curl_pipe_shell", "high" },
    { NULL, NULL }
};

int plugin_guard__is_excluded(const char *rel_parts[], size_t n)
{
    for (size_t i = 0; i < n; i++)
        for (int k = 0; PG_EXCLUDED_DIRS[k]; k++)
            if (strcmp(rel_parts[i], PG_EXCLUDED_DIRS[k]) == 0) return 1;
    return 0;
}

static int str_in(const char *const *list, const char *s)
{
    for (int i = 0; list[i]; i++)
        if (strcmp(list[i], s) == 0) return 1;
    return 0;
}

static const char *pg_remap_severity(const char *pattern_id)
{
    for (int i = 0; PG_SEVERITY_REMAP[i][0]; i++)
        if (strcmp(PG_SEVERITY_REMAP[i][0], pattern_id) == 0)
            return PG_SEVERITY_REMAP[i][1];
    return NULL;
}

/* ── pg_scan_file: faithful port of tools/skills_guard.py:scan_file ────── */

static const char *pg_unicode_char_name(unsigned cp)
{
    /* names mirror skills_guard._unicode_char_name (lowercase) */
    switch (cp) {
    case 0x200b: return "zero-width space";
    case 0x200c: return "zero-width non-joiner";
    case 0x200d: return "zero-width joiner";
    case 0x2060: return "word joiner";
    case 0x2062: return "invisible times";
    case 0x2063: return "invisible separator";
    case 0xfeff: return "zero-width no-break space";
    default: return "invisible character";
    }
}

static void utf8_next(const char **p, unsigned *cp)
{
    const unsigned char c = (unsigned char)**p;
    if (c < 0x80) { *cp = c; *p += 1; }
    else if ((c >> 5) == 0x6 && (*p)[1]) { *cp = c & 0x1f; *p += 1; *cp = (*cp << 6) | ((unsigned char)**p & 0x3f); *p += 1; }
    else if ((c >> 4) == 0xe && (*p)[1] && (*p)[2]) {
        *cp = c & 0x0f; *p += 1; *cp = (*cp << 6) | ((unsigned char)**p & 0x3f); *p += 1;
        *cp = (*cp << 6) | ((unsigned char)**p & 0x3f); *p += 1;
    } else if ((c >> 3) == 0x1e && (*p)[1] && (*p)[2] && (*p)[3]) {
        *cp = c & 0x07; *p += 1;
        for (int k = 0; k < 3; k++) { *cp = (*cp << 6) | ((unsigned char)**p & 0x3f); *p += 1; }
    } else { *cp = c; *p += 1; }
}

static void pg_add_finding(pg_finding_list_t *out, const char *pid,
                           const char *severity, const char *category,
                           const char *file, int line, const char *match,
                           const char *description)
{
    if (out->n >= out->cap) {
        out->cap = out->cap ? out->cap * 2 : 32;
        out->f = realloc(out->f, (size_t)out->cap * sizeof *out->f);
    }
    pg_finding_t *fd = &out->f[out->n++];
    snprintf(fd->pattern_id, sizeof fd->pattern_id, "%s", pid);
    snprintf(fd->severity, sizeof fd->severity, "%s", severity);
    snprintf(fd->category, sizeof fd->category, "%s", category);
    snprintf(fd->file, sizeof fd->file, "%s", file);
    fd->line = line;
    snprintf(fd->match, sizeof fd->match, "%s", match);
    snprintf(fd->description, sizeof fd->description, "%s", description);
}

static int pg_ext_of(const char *path, char *ext, size_t ext_sz)
{
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char *dot = strrchr(base, '.');
    if (!dot) { if (ext_sz) ext[0] = '\0'; return 0; }
    snprintf(ext, ext_sz, "%s", dot);
    for (char *q = ext; *q; q++) *q = (char)tolower((unsigned char)*q);
    return 1;
}

/* ── decoded views: port of tools/skills_guard.py:_decoded_views ───────────
 *
 * The scanner must read every text the file can EXECUTE as, not just the one
 * the naive decode sees. Two holes this closes:
 *   - invalid UTF-8 used to drop the file entirely (`strlen(content) != rd`),
 *     so one bad byte hid a whole payload; the reference decodes with
 *     errors='replace', keeps scanning, and flags `invalid_utf8`.
 *   - a NUL byte split the line, so `c\0url ... | ba\0sh` (which bash runs as
 *     a clean pipeline) was invisible; bash drops NUL bytes, so the NUL-free
 *     view is a second text the file can execute as.
 * A `.py` PEP 263 cookie (`# coding: utf-7`) re-decodes an ASCII-clean file
 * into different text, so the declared codec is decoded too.
 */

typedef struct { char *p; size_t n; } pg_view_t;

static void pg_put_cp(char *out, size_t *o, unsigned cp)
{
    if (cp < 0x80) {
        out[(*o)++] = (char)cp;
    } else if (cp < 0x800) {
        out[(*o)++] = (char)(0xc0 | (cp >> 6));
        out[(*o)++] = (char)(0x80 | (cp & 0x3f));
    } else if (cp < 0x10000) {
        out[(*o)++] = (char)(0xe0 | (cp >> 12));
        out[(*o)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[(*o)++] = (char)(0x80 | (cp & 0x3f));
    } else {
        out[(*o)++] = (char)(0xf0 | (cp >> 18));
        out[(*o)++] = (char)(0x80 | ((cp >> 12) & 0x3f));
        out[(*o)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[(*o)++] = (char)(0x80 | (cp & 0x3f));
    }
}

/* skills_guard._line_at: 1-indexed line at the end of *n* bytes, breaking on
 * CRLF, LF and lone CR. */
static int pg_line_at(const char *s, size_t n)
{
    int line = 1;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\r') {
            if (i + 1 < n && s[i + 1] == '\n') i++;
            line++;
        } else if (s[i] == '\n') {
            line++;
        }
    }
    return line;
}

/* UTF-8 decode with CPython's errors='replace' granularity: an invalid or
 * truncated sequence collapses to one U+FFFD and decoding resumes at the
 * offending byte, so the replacement count (and every byte offset after it)
 * matches the reference text. *first_bad gets the offset of the first invalid
 * start byte (UnicodeDecodeError.start), or (size_t)-1 when the input is clean. */
static char *pg_decode_utf8_replace(const unsigned char *raw, size_t n,
                                    size_t *outlen, size_t *first_bad)
{
    char *out = malloc(n * 3 + 1);
    size_t o = 0;
    *first_bad = (size_t)-1;
    for (size_t i = 0; i < n; ) {
        unsigned c = raw[i];
        if (c < 0x80) { out[o++] = (char)c; i++; continue; }
        size_t need = 0;
        unsigned lo = 0x80, hi = 0xbf;
        if (c < 0xc2 || c > 0xf4) {
            need = 0;                       /* continuation or out-of-range start */
        } else if (c <= 0xdf) {
            need = 2;
        } else if (c == 0xe0) {
            need = 3; lo = 0xa0;
        } else if (c == 0xed) {
            need = 3; hi = 0x9f;            /* no surrogates */
        } else if (c <= 0xef) {
            need = 3;
        } else if (c == 0xf0) {
            need = 4; lo = 0x90;
        } else if (c == 0xf4) {
            need = 4; hi = 0x8f;
        } else {
            need = 4;
        }
        size_t k = 1;
        if (need) {
            while (k < need && i + k < n) {
                unsigned b = raw[i + k];
                unsigned bl = (k == 1) ? lo : 0x80;
                unsigned bh = (k == 1) ? hi : 0xbf;
                if (b < bl || b > bh) break;
                k++;
            }
            if (k == need) {
                memcpy(out + o, raw + i, need);
                o += need;
                i += need;
                continue;
            }
        }
        if (*first_bad == (size_t)-1) *first_bad = i;
        pg_put_cp(out, &o, 0xfffd);
        i += k;
    }
    out[o] = '\0';
    *outlen = o;
    return out;
}

static char *pg_decode_latin1(const unsigned char *raw, size_t n, size_t *outlen)
{
    char *out = malloc(n * 2 + 1);
    size_t o = 0;
    for (size_t i = 0; i < n; i++) pg_put_cp(out, &o, raw[i]);
    out[o] = '\0';
    *outlen = o;
    return out;
}

/* cp1252 = latin-1 plus printable glyphs in 0x80..0x9f (0xFFFD where the
 * codec leaves a byte undefined, as errors='replace' does). */
static const unsigned short PG_CP1252_HIGH[32] = {
    0x20ac, 0xfffd, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,
    0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0xfffd, 0x017d, 0xfffd,
    0xfffd, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
    0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0xfffd, 0x017e, 0x0178
};

static char *pg_decode_cp1252(const unsigned char *raw, size_t n, size_t *outlen)
{
    char *out = malloc(n * 3 + 1);
    size_t o = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned cp = raw[i];
        if (cp >= 0x80 && cp <= 0x9f) cp = PG_CP1252_HIGH[cp - 0x80];
        pg_put_cp(out, &o, cp);
    }
    out[o] = '\0';
    *outlen = o;
    return out;
}

static char *pg_decode_ascii(const unsigned char *raw, size_t n, size_t *outlen)
{
    char *out = malloc(n * 3 + 1);
    size_t o = 0;
    for (size_t i = 0; i < n; i++)
        pg_put_cp(out, &o, raw[i] < 0x80 ? raw[i] : 0xfffd);
    out[o] = '\0';
    *outlen = o;
    return out;
}

static int pg_b64val(unsigned char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

/* utf-7: direct characters pass through; `+-` is a literal '+'; a `+`-run is
 * modified base64 carrying UTF-16BE. That is how an ASCII-clean `.py` hides a
 * payload the UTF-8 view cannot see. Malformed runs become U+FFFD rather than
 * aborting the decode (they can only add text, never hide it). */
static char *pg_decode_utf7(const unsigned char *raw, size_t n, size_t *outlen)
{
    char *out = malloc(n * 3 + 16);
    size_t o = 0, i = 0;
    while (i < n) {
        unsigned c = raw[i];
        if (c != '+') { pg_put_cp(out, &o, c); i++; continue; }
        if (i + 1 < n && raw[i + 1] == '-') { out[o++] = '+'; i += 2; continue; }
        i++;
        unsigned char units[1024];
        size_t nu = 0;
        unsigned acc = 0;
        int accbits = 0, bad = 0;
        while (i < n && raw[i] != '-') {
            int v = pg_b64val(raw[i]);
            if (v < 0) { bad = 1; break; }
            acc = (acc << 6) | (unsigned)v;
            accbits += 6;
            while (accbits >= 8) {
                accbits -= 8;
                if (nu < sizeof units) units[nu++] = (unsigned char)((acc >> accbits) & 0xff);
            }
            i++;
        }
        if (bad) {
            i++;                        /* CPython consumes the offending char; a
                                         * following '-' stays a literal */
            pg_put_cp(out, &o, 0xfffd);
            continue;
        }
        if (i < n && raw[i] == '-') i++;
        if (accbits >= 6) { pg_put_cp(out, &o, 0xfffd); continue; }
        size_t k = 0;
        while (k + 1 < nu) {
            unsigned u = ((unsigned)units[k] << 8) | units[k + 1];
            k += 2;
            if (u >= 0xd800 && u <= 0xdbff) {
                if (k + 1 < nu) {
                    unsigned v2 = ((unsigned)units[k] << 8) | units[k + 1];
                    if (v2 >= 0xdc00 && v2 <= 0xdfff) {
                        k += 2;
                        pg_put_cp(out, &o,
                                  0x10000 + ((u - 0xd800) << 10) + (v2 - 0xdc00));
                        continue;
                    }
                } else {
                    /* trailing half unit: one replacement covers both */
                    pg_put_cp(out, &o, 0xfffd);
                    k = nu;
                    continue;
                }
            }
            pg_put_cp(out, &o, (u >= 0xd800 && u <= 0xdfff) ? 0xfffd : u);
        }
        if (k < nu) pg_put_cp(out, &o, 0xfffd);   /* dangling byte */
    }
    out[o] = '\0';
    *outlen = o;
    return out;
}

/* ── PEP 263 cookie (tokenize.detect_encoding) ─────────────────────────── */

static int pg_is_sp(unsigned char c) { return c == ' ' || c == '\t' || c == '\f'; }

/* ^[ \t\f]*#.*?coding[:=][ \t]*([-\w.]+) */
static int pg_cookie_name(const unsigned char *line, size_t n, char *out,
                          size_t outsz)
{
    size_t i = 0;
    while (i < n && pg_is_sp(line[i])) i++;
    if (i >= n || line[i] != '#') return 0;
    for (size_t j = i + 1; j + 6 <= n; j++) {
        if (memcmp(line + j, "coding", 6) != 0) continue;
        size_t k = j + 6;
        if (k >= n || (line[k] != ':' && line[k] != '=')) continue;
        k++;
        while (k < n && (line[k] == ' ' || line[k] == '\t')) k++;
        size_t s = k;
        while (k < n && (isalnum(line[k]) || line[k] == '-' || line[k] == '_' ||
                         line[k] == '.'))
            k++;
        if (k == s) continue;
        if (k - s >= outsz) return 0;
        memcpy(out, line + s, k - s);
        out[k - s] = '\0';
        return 1;
    }
    return 0;
}

/* tokenize._get_normal_name, then the same canonical names detect_encoding
 * hands back (`latin-1` -> `iso-8859-1`, `utf8` -> `utf-8`). */
static void pg_normalize_enc(const char *orig, char *out, size_t outsz)
{
    char tmp[16];
    size_t m = strlen(orig) < 12 ? strlen(orig) : 12;
    for (size_t i = 0; i < m; i++) {
        char c = (char)tolower((unsigned char)orig[i]);
        tmp[i] = (c == '_') ? '-' : c;
    }
    tmp[m] = '\0';
    if (strcmp(tmp, "utf-8") == 0 || strncmp(tmp, "utf-8-", 6) == 0) {
        snprintf(out, outsz, "utf-8");
        return;
    }
    if (strcmp(tmp, "latin-1") == 0 || strcmp(tmp, "iso-8859-1") == 0 ||
        strcmp(tmp, "iso-latin-1") == 0 || strncmp(tmp, "latin-1-", 8) == 0 ||
        strncmp(tmp, "iso-8859-1-", 11) == 0 ||
        strncmp(tmp, "iso-latin-1-", 12) == 0) {
        snprintf(out, outsz, "iso-8859-1");
        return;
    }
    snprintf(out, outsz, "%s", orig);
}

static size_t pg_line_end(const unsigned char *raw, size_t n, size_t start)
{
    size_t i = start;
    while (i < n && raw[i] != '\n') i++;
    return i < n ? i + 1 : n;   /* readline() keeps the newline */
}

/* Codec families this port transcodes, keyed on the normalized name. */
static int pg_codec_kind(const char *name)
{
    char key[64];
    size_t o = 0;
    for (const char *s = name; *s && o + 1 < sizeof key; s++)
        if (isalnum((unsigned char)*s)) key[o++] = (char)tolower((unsigned char)*s);
    key[o] = '\0';
    if (!strcmp(key, "latin1") || !strcmp(key, "latin") ||
        !strcmp(key, "iso88591") || !strcmp(key, "cp819") ||
        !strcmp(key, "l1") || !strcmp(key, "8859"))
        return 1;
    if (!strcmp(key, "cp1252") || !strcmp(key, "windows1252") ||
        !strcmp(key, "1252"))
        return 2;
    if (!strcmp(key, "ascii") || !strcmp(key, "usascii") || !strcmp(key, "646"))
        return 3;
    if (!strcmp(key, "utf7") || !strcmp(key, "u7")) return 4;
    return 0;
}

/* Codecs Python resolves but this port cannot transcode: flagged and shown
 * through the latin-1 view (the reference's own fallback when a codec refuses
 * errors='replace'). Anything else makes tokenize.detect_encoding raise
 * SyntaxError, which the reference suppresses — no finding, no extra view. */
static int pg_codec_known(const char *name)
{
    static const char *const KNOWN[] = {
        "iso88592", "iso88593", "iso88594", "iso88595", "iso88596",
        "iso88597", "iso88598", "iso88599", "iso885910", "iso885913",
        "iso885914", "iso885915", "iso885916", "cp437", "cp850", "cp866",
        "cp932", "cp936", "cp949", "cp950", "gbk", "gb2312", "gb18030",
        "big5", "shiftjis", "sjis", "eucjp", "euckr", "koi8r", "koi8u",
        "macroman", "cp1250", "cp1251", "cp1253", "cp1254", "cp1255",
        "cp1256", "cp1257", "cp1258", NULL
    };
    char key[64];
    size_t o = 0;
    for (const char *s = name; *s && o + 1 < sizeof key; s++)
        if (isalnum((unsigned char)*s)) key[o++] = (char)tolower((unsigned char)*s);
    key[o] = '\0';
    for (int i = 0; KNOWN[i]; i++)
        if (strcmp(KNOWN[i], key) == 0) return 1;
    return 0;
}

/* Returns 1 and the normalized codec name when the `.py` declares a codec
 * that is not UTF-8 (the only case that adds a view); 0 otherwise, which
 * includes every SyntaxError detect_encoding would raise. */
static int pg_declared_codec(const unsigned char *raw, size_t n, char *name,
                             size_t namesz)
{
    size_t bom = (n >= 3 && raw[0] == 0xef && raw[1] == 0xbb && raw[2] == 0xbf)
                     ? 3 : 0;
    if (bom >= n) return 0;
    size_t e1 = pg_line_end(raw, n, bom);
    char cookie[64];
    size_t checked_end;
    if (pg_cookie_name(raw + bom, e1 - bom, cookie, sizeof cookie)) {
        checked_end = e1;
    } else {
        /* blank_re: only a comment/blank first line lets the second speak */
        size_t i = bom;
        while (i < e1 && pg_is_sp(raw[i])) i++;
        if (i < n && !(raw[i] == '#' || raw[i] == '\r' || raw[i] == '\n'))
            return 0;
        if (e1 >= n) return 0;
        size_t e2 = pg_line_end(raw, n, e1);
        if (!pg_cookie_name(raw + e1, e2 - e1, cookie, sizeof cookie)) return 0;
        checked_end = e2;
    }
    for (size_t i = bom; i < checked_end; i++)
        if (raw[i] == '\0') return 0;   /* "source code cannot contain null bytes" */
    pg_normalize_enc(cookie, name, namesz);
    if (strcmp(name, "utf-8") == 0) return 0;      /* utf-8-sig decodes the same text */
    if (pg_codec_kind(name) == 0 && !pg_codec_known(name)) return 0;
    return 1;
}

/* ── per-text scan (skills_guard._scan_text) ───────────────────────────── */

static void pg_scan_text(const char *text, size_t len, const char *rel_path,
                         pg_finding_list_t *out)
{
    /* read_bytes skips newline translation: CRLF and lone CR both break lines */
    char *buf = malloc(len + 2);
    size_t o = 0;
    for (size_t i = 0; i < len; i++) {
        if (text[i] == '\r') {
            buf[o++] = '\n';
            if (i + 1 < len && text[i + 1] == '\n') i++;
        } else {
            buf[o++] = text[i];
        }
    }
    buf[o] = '\0';

    size_t nlines = 1;
    for (size_t i = 0; i < o; i++)
        if (buf[i] == '\n') nlines++;
    char **lines = malloc(nlines * sizeof *lines);
    size_t ln = 0;
    char *start = buf;
    for (size_t i = 0; i <= o; i++) {
        if (i == o || buf[i] == '\n') {
            if (i < o) buf[i] = '\0';
            lines[ln++] = start;
            start = buf + i + 1;
        }
    }

    /* regex patterns: one finding max per (pattern, line) */
    for (int t = 0; PG_THREAT_PATTERNS[t].pattern; t++) {
        if (PG_THREAT_PATTERNS[t].flags == PG_PATTERN_FLAGS_SKIP) continue;
        /* re.IGNORECASE, as the reference compiles every threat pattern: a case-sensitive match misses
         * PASSWORD="..." and GITHUB_TOKEN = "ghp_..." entirely, so the port installed plugins the
         * reference blocks. */
        hregex_t *re = regex_compile(PG_THREAT_PATTERNS[t].pattern, REGEX_FLAG_ICASE);
        if (!re) continue;
        for (size_t i = 0; i < ln; i++) {
            regex_match_t *m = regex_search(re, lines[i]);
            if (m && m->matched) {
                char matched_text[256];
                const char *ls = lines[i];
                while (*ls && isspace((unsigned char)*ls)) ls++;
                const char *le = ls + strlen(ls);
                while (le > ls && isspace((unsigned char)le[-1])) le--;
                size_t ml = (size_t)(le - ls);
                int trunc = ml > 120;
                if (trunc) ml = 117;
                memcpy(matched_text, ls, ml);
                matched_text[ml] = '\0';
                if (trunc) strcat(matched_text, "...");
                pg_add_finding(out, PG_THREAT_PATTERNS[t].id,
                               PG_THREAT_PATTERNS[t].severity,
                               PG_THREAT_PATTERNS[t].category, rel_path,
                               (int)i + 1, matched_text,
                               PG_THREAT_PATTERNS[t].description);
            }
            regex_match_free(m);
        }
        regex_free(re);
    }

    /* invisible unicode detection: one finding per line */
    for (size_t i = 0; i < ln; i++) {
        for (int k = 0; PG_INVISIBLE_CHARS[k].name; k++) {
            /* search the UTF-8 encoding of this codepoint */
            unsigned cp = PG_INVISIBLE_CHARS[k].cp;
            char enc[5];
            size_t el = 0;
            pg_put_cp(enc, &el, cp);
            enc[el] = '\0';
            if (strstr(lines[i], enc)) {
                char match[64], desc[192];
                snprintf(match, sizeof match, "U+%04X (%s)", cp,
                         pg_unicode_char_name(cp));
                snprintf(desc, sizeof desc,
                         "invisible unicode character %s "
                         "(possible text hiding/injection)",
                         pg_unicode_char_name(cp));
                pg_add_finding(out, "invisible_unicode", "high", "injection",
                               rel_path, (int)i + 1, match, desc);
                break;
            }
        }
    }

    free(lines);
    free(buf);
}

static int pg_sev_rank(const char *s)
{
    if (strcmp(s, "critical") == 0) return 0;
    if (strcmp(s, "high") == 0) return 1;
    if (strcmp(s, "medium") == 0) return 2;
    if (strcmp(s, "low") == 0) return 3;
    return 4;
}

/* scan_file merge: an extra view adds hits the primary decode missed and
 * upgrades one another view scored higher (NUL-stripping can restore the token
 * that lifts a finding to critical). Keyed on (pattern_id, line). */
static void pg_merge_findings(pg_finding_list_t *acc, const pg_finding_list_t *add)
{
    for (int i = 0; i < add->n; i++) {
        const pg_finding_t *f = &add->f[i];
        int hit = -1;
        for (int k = 0; k < acc->n; k++)
            if (acc->f[k].line == f->line &&
                strcmp(acc->f[k].pattern_id, f->pattern_id) == 0) {
                hit = k;
                break;
            }
        if (hit < 0)
            pg_add_finding(acc, f->pattern_id, f->severity, f->category,
                           f->file, f->line, f->match, f->description);
        else if (pg_sev_rank(f->severity) < pg_sev_rank(acc->f[hit].severity))
            acc->f[hit] = *f;
    }
}

void pg_scan_file(const char *filepath, const char *rel_path,
                  pg_finding_list_t *out)
{
    char ext[32], base[512];
    const char *slash = strrchr(filepath, '/');
    snprintf(base, sizeof base, "%s", slash ? slash + 1 : filepath);

    /* suffix filter: scannable text types only (SKILL.md always scanned) */
    pg_ext_of(filepath, ext, sizeof ext);
    int scannable = str_in(PG_SCANNABLE_EXTENSIONS, ext);
    if (!scannable && strcmp(base, "SKILL.md") != 0) return;

    FILE *fp = fopen(filepath, "rb");
    if (!fp) return;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0) { fclose(fp); return; }
    unsigned char *raw = malloc((size_t)sz);
    size_t rd = fread(raw, 1, (size_t)sz, fp);
    fclose(fp);
    if (rd == 0) { free(raw); return; }

    if (!rel_path || !*rel_path) rel_path = base;

    /* utf-8-sig: a leading BOM is not text and error offsets skip it */
    size_t bom = (rd >= 3 && raw[0] == 0xef && raw[1] == 0xbb && raw[2] == 0xbf)
                     ? 3 : 0;

    pg_view_t views[4];
    int nv = 0;
    size_t first_bad = (size_t)-1, plen = 0;
    char *primary = pg_decode_utf8_replace(raw + bom, rd - bom, &plen, &first_bad);
    views[nv].p = primary;
    views[nv].n = plen;
    nv++;

    pg_finding_list_t dec = {0};
    if (first_bad != (size_t)-1)
        pg_add_finding(&dec, "invalid_utf8", "high", "injection", rel_path,
                       pg_line_at((const char *)raw + bom, first_bad),
                       "non-UTF-8 bytes",
                       "invalid UTF-8 decoded with replacement (possible "
                       "encoding-obfuscated payload)");

    if (strcmp(ext, ".py") == 0) {
        char codec[64];
        if (pg_declared_codec(raw, rd, codec, sizeof codec)) {
            char *alt = NULL;
            size_t alen = 0;
            switch (pg_codec_kind(codec)) {
            case 1: alt = pg_decode_latin1(raw, rd, &alen); break;
            case 2: alt = pg_decode_cp1252(raw, rd, &alen); break;
            case 3: alt = pg_decode_ascii(raw, rd, &alen); break;
            case 4: alt = pg_decode_utf7(raw, rd, &alen); break;
            default: {
                /* A codec this port cannot transcode: pure-ASCII bytes run
                 * exactly the text already scanned, so only a file that
                 * actually carries high bytes needs the latin-1 view. */
                int ascii_only = 1;
                for (size_t i = 0; i < rd; i++)
                    if (raw[i] > 0x7f) { ascii_only = 0; break; }
                if (!ascii_only) alt = pg_decode_latin1(raw, rd, &alen);
                break;
            }
            }
            if (alt && (alen != plen || memcmp(alt, primary, plen) != 0)) {
                views[nv].p = alt;
                views[nv].n = alen;
                nv++;
                char match[96], desc[192];
                snprintf(match, sizeof match, "coding: %s", codec);
                snprintf(desc, sizeof desc,
                         "Python source declares the %s encoding (possible "
                         "encoding-obfuscated payload)", codec);
                pg_add_finding(&dec, "non_utf8_source_encoding", "high",
                               "obfuscation", rel_path, 1, match, desc);
            } else {
                free(alt);
            }
        }
    }

    const char *nul = memchr(primary, '\0', plen);
    if (nul) {
        char *stripped = malloc(plen + 1);
        size_t so = 0;
        for (size_t i = 0; i < plen; i++)
            if (primary[i] != '\0') stripped[so++] = primary[i];
        stripped[so] = '\0';
        views[nv].p = stripped;
        views[nv].n = so;
        nv++;
        pg_add_finding(&dec, "nul_byte", "high", "obfuscation", rel_path,
                       pg_line_at(primary, (size_t)(nul - primary)), "NUL byte",
                       "NUL byte in a text file (possible pattern-splitting "
                       "obfuscation)");
    }

    pg_finding_list_t merged = {0};
    pg_scan_text(views[0].p, views[0].n, rel_path, &merged);
    for (int k = 1; k < nv; k++) {
        pg_finding_list_t extra = {0};
        pg_scan_text(views[k].p, views[k].n, rel_path, &extra);
        pg_merge_findings(&merged, &extra);
        free(extra.f);
    }

    for (int i = 0; i < dec.n; i++)
        pg_add_finding(out, dec.f[i].pattern_id, dec.f[i].severity,
                       dec.f[i].category, dec.f[i].file, dec.f[i].line,
                       dec.f[i].match, dec.f[i].description);
    for (int i = 0; i < merged.n; i++)
        pg_add_finding(out, merged.f[i].pattern_id, merged.f[i].severity,
                       merged.f[i].category, merged.f[i].file, merged.f[i].line,
                       merged.f[i].match, merged.f[i].description);

    free(dec.f);
    free(merged.f);
    for (int k = 0; k < nv; k++) free(views[k].p);
    free(raw);
}

/* ── plugin-specific logic (tools/plugin_guard.py proper) ─────────────── */

const char *const *plugin_guard_excluded_dirs(void) { return PG_EXCLUDED_DIRS; }
const char *const *plugin_guard_code_extensions(void) { return PG_CODE_FILE_EXTENSIONS; }

int plugin_guard__pattern_exempt_on_code(const char *pattern_id)
{
    return str_in(PG_CODE_EXEMPT_PATTERN_IDS, pattern_id);
}

/* ── Python source structure: docstrings and the __main__ self-test guard ─
 *
 * Faithful reduction of slermes_cli/plugins_install_scan.py:
 *   _docstring_lines            -> pg_py_mark_docstrings
 *   _main_guard_body_lines      -> pg_py_mark_main_guard
 *   _declares_non_utf8_source   -> pg_py_declares_non_utf8
 *   _docstring_cap              -> pg_docstring_cap
 *   _comment_severity           -> pg_comment_severity
 *   STEP_DOWN                   -> pg_sev_step_down
 *   is_agent_facing             -> pg_is_agent_facing
 *   _is_defensive_documentation -> pg_is_defensive_documentation
 *   MAIN_GUARD_DEMOTIONS        -> pg_main_guard_demotion
 *
 * The reference asks CPython's ``ast``. The port answers the same two questions
 * with a tokenizer: which lines hold only docstring prose, and which lines run
 * only under ``if __name__ == "__main__":``. Both fail closed — a file the
 * analyser cannot make sense of (NUL byte, non-UTF-8 coding cookie, invalid
 * Python) yields no marks and every finding keeps its conservative severity.
 */

enum {
    PG_PT_NAME = 1, PG_PT_STRING, PG_PT_NUMBER, PG_PT_OP,
    PG_PT_NEWLINE, PG_PT_INDENT, PG_PT_DEDENT
};

typedef struct {
    int kind;
    int row, endrow;   /* 1-based source lines spanned */
    int fstring;       /* PG_PT_STRING: f-prefixed (JoinedStr, never a docstring) */
    int bracket;       /* open-bracket depth in effect at this token */
    size_t off, len;   /* token text inside the analysed buffer */
} pg_pytok_t;

typedef struct { pg_pytok_t *t; size_t n, cap; } pg_pytoks_t;

static void pg_tok_push(pg_pytoks_t *ts, int kind, int row, int endrow,
                        int fstring, int bracket, size_t off, size_t len)
{
    if (ts->n >= ts->cap) {
        ts->cap = ts->cap ? ts->cap * 2 : 256;
        ts->t = realloc(ts->t, ts->cap * sizeof *ts->t);
        if (!ts->t) return;
    }
    pg_pytok_t *t = &ts->t[ts->n++];
    t->kind = kind;
    t->row = t->endrow = row;
    t->endrow = endrow;
    t->fstring = fstring;
    t->bracket = bracket;
    t->off = off;
    t->len = len;
}

static int pg_py_name_start(unsigned char c)
{
    return isalpha(c) || c == '_' || c >= 0x80;
}

static int pg_py_name_char(unsigned char c)
{
    return isalnum(c) || c == '_' || c >= 0x80;
}

/* Consume one string literal (prefix already skipped); *pi ends after the
 * closing quote. Single-quoted literals stop at an unescaped newline. */
static void pg_py_tok_string(const char *s, size_t len, size_t *pi, int *prow,
                             int fstring, int bracket, pg_pytoks_t *ts)
{
    size_t i = *pi, start = i;
    int startrow = *prow, row = *prow;
    char q = s[i];
    int triple = (i + 2 < len && s[i + 1] == q && s[i + 2] == q);

    i += triple ? 3 : 1;
    while (i < len) {
        char c = s[i];
        if (c == '\\' && i + 1 < len) {
            if (s[i + 1] == '\n') { row++; i += 2; continue; }
            if (s[i + 1] == '\r') {
                i += 2;
                if (i < len && s[i] == '\n') { row++; i++; }
                continue;
            }
            i += 2;
            continue;
        }
        if (c == '\n') {
            if (!triple) break;
            row++;
            i++;
            continue;
        }
        if (c == q) {
            if (!triple) { i++; break; }
            if (i + 2 < len && s[i + 1] == q && s[i + 2] == q) { i += 3; break; }
        }
        i++;
    }
    pg_tok_push(ts, PG_PT_STRING, startrow, row, fstring, bracket, start, i - start);
    *pi = i;
    *prow = row;
}

static pg_pytok_t *pg_py_tokenize(const char *s, size_t len, size_t *out_n)
{
    pg_pytoks_t ts = {0};
    int indents[256];
    int nind = 1;
    size_t i = 0;
    int row = 1, at_start = 1, bracket = 0;

    indents[0] = 0;
    while (i < len) {
        char c = s[i];
        if (c == '\r') { i++; continue; }

        if (at_start && bracket == 0) {
            size_t j = i;
            int col = 0;
            while (j < len && (s[j] == ' ' || s[j] == '\t' || s[j] == '\f')) {
                if (s[j] == '\t') col = (col / 8 + 1) * 8;
                else if (s[j] == '\f') col = 0;
                else col++;
                j++;
            }
            if (j >= len) { i = j; break; }
            if (s[j] == '\n' || s[j] == '#') {   /* blank or comment-only line */
                while (j < len && s[j] != '\n') j++;
                if (j < len) { j++; row++; }
                i = j;
                continue;
            }
            if (col > indents[nind - 1] && nind < 256) {
                indents[nind++] = col;
                pg_tok_push(&ts, PG_PT_INDENT, row, row, 0, bracket, 0, 0);
            } else if (col < indents[nind - 1]) {
                while (nind > 1 && col < indents[nind - 1]) {
                    nind--;
                    pg_tok_push(&ts, PG_PT_DEDENT, row, row, 0, bracket, 0, 0);
                }
                if (col != indents[nind - 1]) indents[nind - 1] = col;
            }
            i = j;
            at_start = 0;
            continue;
        }

        if (c == '#') { while (i < len && s[i] != '\n') i++; continue; }
        if (c == ' ' || c == '\t' || c == '\f') { i++; continue; }
        if (c == '\\' && i + 1 < len && (s[i + 1] == '\n' || s[i + 1] == '\r')) {
            i++;
            if (i < len && s[i] == '\r') i++;
            if (i < len && s[i] == '\n') { i++; row++; }
            continue;
        }
        if (c == '\n') {
            i++;
            row++;
            if (bracket == 0) {
                pg_tok_push(&ts, PG_PT_NEWLINE, row - 1, row - 1, 0, 0, 0, 0);
                at_start = 1;
            }
            continue;
        }
        if (c == '"' || c == '\'') {
            pg_py_tok_string(s, len, &i, &row, 0, bracket, &ts);
            continue;
        }
        if (pg_py_name_start((unsigned char)c)) {
            size_t st = i;
            while (i < len && pg_py_name_char((unsigned char)s[i])) i++;
            /* string prefix directly before the quote: r/b/u/f combinations */
            if (i < len && (s[i] == '"' || s[i] == '\'') && i - st <= 2) {
                int ok = 1, fstr = 0;
                for (size_t k = st; k < i; k++) {
                    char p = (char)tolower((unsigned char)s[k]);
                    if (p == 'f') fstr = 1;
                    else if (p != 'r' && p != 'b' && p != 'u') ok = 0;
                }
                if (ok) {
                    pg_py_tok_string(s, len, &i, &row, fstr, bracket, &ts);
                    continue;
                }
            }
            pg_tok_push(&ts, PG_PT_NAME, row, row, 0, bracket, st, i - st);
            continue;
        }
        if (isdigit((unsigned char)c) ||
            (c == '.' && i + 1 < len && isdigit((unsigned char)s[i + 1]))) {
            size_t st = i;
            while (i < len && (isalnum((unsigned char)s[i]) || s[i] == '_' || s[i] == '.'))
                i++;
            pg_tok_push(&ts, PG_PT_NUMBER, row, row, 0, bracket, st, i - st);
            continue;
        }
        {
            size_t st = i;
            char a = s[i];
            char b = (i + 1 < len) ? s[i + 1] : '\0';
            size_t adv = 1;
            static const char *const twos[] = {
                "**", "//", "==", "!=", "<=", ">=", "<<", ">>", ":=", "->",
                "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "@=", NULL
            };
            for (int k = 0; twos[k]; k++)
                if (a == twos[k][0] && b == twos[k][1]) { adv = 2; break; }
            i += adv;
            if (a == '(' || a == '[' || a == '{') bracket++;
            else if ((a == ')' || a == ']' || a == '}') && bracket > 0) bracket--;
            pg_tok_push(&ts, PG_PT_OP, row, row, 0, bracket, st, adv);
        }
    }
    while (nind > 1) {   /* close every open block at EOF */
        nind--;
        pg_tok_push(&ts, PG_PT_DEDENT, row, row, 0, 0, 0, 0);
    }
    *out_n = ts.n;
    return ts.t;
}

static int pg_tok_text_is(const char *src, const pg_pytok_t *t, const char *want)
{
    size_t l = strlen(want);
    return t && t->kind == PG_PT_NAME && t->len == l &&
           strncmp(src + t->off, want, l) == 0;
}

static int pg_tok_op_is(const char *src, const pg_pytok_t *t, const char *want)
{
    size_t l = strlen(want);
    return t && t->kind == PG_PT_OP && t->len == l &&
           strncmp(src + t->off, want, l) == 0;
}

static int pg_py_string_value_is(const char *src, const pg_pytok_t *t, const char *want)
{
    if (!t || t->kind != PG_PT_STRING) return 0;
    const char *p = src + t->off;
    size_t n = t->len, q = 0;
    while (q < n && p[q] != '"' && p[q] != '\'') q++;
    if (q >= n) return 0;
    char quote = p[q];
    size_t close = (q + 2 < n && p[q + 1] == quote && p[q + 2] == quote) ? 3 : 1;
    size_t body = q + close;
    if (n < body + close) return 0;
    size_t blen = n - body - close, wl = strlen(want);
    return blen == wl && memcmp(p + body, want, wl) == 0;
}

/* A statement that is nothing but string literal(s) closing its logical line is
 * the docstring of the suite it opens (``_DOCSTRING_OWNERS``: module, class,
 * def, async def). Lines are candidates here; code tokens elsewhere subtract
 * them, exactly as the reference subtracts every other ast node's span. */
static void pg_py_mark_docstring_stmt(const char *src, const pg_pytok_t *t,
                                      size_t n, size_t at, unsigned char *cand,
                                      unsigned char *isdoc)
{
    size_t k = at;
    int nstr = 0;
    (void)src;
    while (k < n && t[k].kind == PG_PT_STRING && !t[k].fstring) { nstr++; k++; }
    if (!nstr) return;
    /* `"""x"""; y = 1` still has the Expr as the suite's first statement; the
     * following code subtracts the shared line while keeping the prose lines. */
    if (k >= n) return;
    if (!(t[k].kind == PG_PT_NEWLINE ||
          (t[k].kind == PG_PT_OP && t[k].len == 1 && src[t[k].off] == ';')))
        return;
    for (size_t m = at; m < k; m++) {
        isdoc[m] = 1;
        for (int r = t[m].row; r <= t[m].endrow; r++) cand[r] = 1;
    }
}

static void pg_py_mark_docstrings(const char *src, const pg_pytok_t *t, size_t n,
                                  unsigned char *doc, int maxrow)
{
    unsigned char *cand = calloc((size_t)maxrow + 2, 1);
    unsigned char *code = calloc((size_t)maxrow + 2, 1);
    unsigned char *isdoc = calloc(n ? n : 1, 1);
    if (!cand || !code || !isdoc) { free(cand); free(code); free(isdoc); return; }

    /* module docstring: the module body's first statement */
    size_t first = 0;
    while (first < n && (t[first].kind == PG_PT_INDENT ||
                         t[first].kind == PG_PT_DEDENT ||
                         t[first].kind == PG_PT_NEWLINE))
        first++;
    if (first < n) pg_py_mark_docstring_stmt(src, t, n, first, cand, isdoc);

    /* class/def body docstrings: the statement right after the header colon */
    size_t line_first = 0;
    int line_open = 0;
    for (size_t k = 0; k < n; k++) {
        if (t[k].kind == PG_PT_NEWLINE) { line_open = 0; continue; }
        if (t[k].kind == PG_PT_INDENT || t[k].kind == PG_PT_DEDENT) continue;
        if (!line_open) { line_open = 1; line_first = k; }
        if (t[k].kind != PG_PT_OP || t[k].bracket != 0) continue;
        if (!(t[k].len == 1 && src[t[k].off] == ':')) continue;
        int header = pg_tok_text_is(src, &t[line_first], "def") ||
                     pg_tok_text_is(src, &t[line_first], "class");
        if (!header && pg_tok_text_is(src, &t[line_first], "async"))
            header = line_first + 1 < k && pg_tok_text_is(src, &t[line_first + 1], "def");
        if (!header) continue;
        size_t body = k + 1;
        if (body < n && t[body].kind == PG_PT_NEWLINE) {
            body++;
            while (body < n && t[body].kind == PG_PT_INDENT) body++;
        }
        if (body < n) pg_py_mark_docstring_stmt(src, t, n, body, cand, isdoc);
    }

    /* any token outside a docstring statement makes its line executable code */
    for (size_t k = 0; k < n; k++) {
        if (t[k].kind == PG_PT_NEWLINE || t[k].kind == PG_PT_INDENT ||
            t[k].kind == PG_PT_DEDENT || isdoc[k])
            continue;
        for (int r = t[k].row; r <= t[k].endrow && r <= maxrow; r++) code[r] = 1;
    }
    for (int r = 1; r <= maxrow; r++)
        if (cand[r] && !code[r]) doc[r] = 1;

    free(cand);
    free(code);
    free(isdoc);
}

/* Lines a root-level `if __name__ == "__main__":` body executes (_is_main_guard
 * + _main_guard_body_lines). Every `if` node is considered, nested ones too. */
static void pg_py_mark_main_guard(const char *src, const pg_pytok_t *t, size_t n,
                                  unsigned char *mg, int maxrow)
{
    for (size_t k = 0; k + 4 < n; k++) {
        if (!pg_tok_text_is(src, &t[k], "if")) continue;
        const pg_pytok_t *a = &t[k + 1], *b = &t[k + 2], *c = &t[k + 3];
        const pg_pytok_t *d = &t[k + 4];
        int is_guard =
            (pg_tok_text_is(src, a, "__name__") && pg_tok_op_is(src, b, "==") &&
             pg_py_string_value_is(src, c, "__main__") && pg_tok_op_is(src, d, ":")) ||
            (pg_py_string_value_is(src, a, "__main__") && pg_tok_op_is(src, b, "==") &&
             pg_tok_text_is(src, c, "__name__") && pg_tok_op_is(src, d, ":"));
        if (!is_guard) continue;

        size_t start = k + 5, last = start;
        if (start < n && t[start].kind == PG_PT_NEWLINE) {
            start++;
            if (start >= n || t[start].kind != PG_PT_INDENT) continue;
            int depth = 0;
            size_t m = start;
            for (; m < n; m++) {
                if (t[m].kind == PG_PT_INDENT) depth++;
                else if (t[m].kind == PG_PT_DEDENT) {
                    if (--depth == 0) break;
                } else last = m;
            }
            if (last < start) last = start;
        } else {
            size_t m = start;
            for (; m < n && t[m].kind != PG_PT_NEWLINE; m++) last = m;
            if (start >= n) continue;
        }
        if (last >= n) last = n - 1;
        int r0 = t[start].row, r1 = t[last].row;
        if (r0 < 1) r0 = 1;
        if (r1 > maxrow) r1 = maxrow;
        for (int r = r0; r <= r1; r++) mg[r] = 1;
    }
}

/* PEP 263 cookie that makes CPython run a different text than the UTF-8 parse
 * the docstring spans come from: fail closed (_declares_non_utf8_source). */
static int pg_py_declares_non_utf8(const char *src, size_t len)
{
    size_t pos = 0;
    for (int line = 0; line < 2 && pos < len; line++) {
        size_t e = pos;
        while (e < len && src[e] != '\n') e++;
        const char *p = src + pos;
        size_t l = e - pos, hash = l;
        for (size_t k = 0; k < l; k++)
            if (p[k] == '#') { hash = k; break; }
        for (size_t k = hash; k + 6 <= l; k++) {
            if (strncmp(p + k, "coding", 6) != 0) continue;
            size_t q = k + 6;
            while (q < l && (p[q] == ' ' || p[q] == '\t')) q++;
            if (q >= l || (p[q] != ':' && p[q] != '=')) continue;
            q++;
            while (q < l && (p[q] == ' ' || p[q] == '\t')) q++;
            size_t s0 = q;
            while (q < l && (isalnum((unsigned char)p[q]) || p[q] == '-' ||
                             p[q] == '_' || p[q] == '.'))
                q++;
            size_t el = q - s0;
            char enc[32];
            if (el == 0 || el >= sizeof enc) return 1;
            memcpy(enc, p + s0, el);
            enc[el] = '\0';
            for (char *z = enc; *z; z++) *z = (char)tolower((unsigned char)*z);
            return !(strcmp(enc, "utf-8") == 0 || strcmp(enc, "utf8") == 0 ||
                     strcmp(enc, "utf-8-sig") == 0 || strcmp(enc, "utf8-sig") == 0);
        }
        if (e < len) pos = e + 1;
        else pos = e;
    }
    return 0;
}

static char *pg_read_all(const char *path, size_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long sz = ftell(fp);
    if (sz < 0) { fclose(fp); return NULL; }
    rewind(fp);
    char *b = malloc((size_t)sz + 1);
    if (!b) { fclose(fp); return NULL; }
    size_t rd = fread(b, 1, (size_t)sz, fp);
    b[rd] = '\0';
    fclose(fp);
    *out_len = rd;
    return b;
}

/* Both mark arrays are <maxrow+2> bytes, 1-based; NULL when nothing is known
 * (missing/unreadable file, NUL byte, invalid source: ast.parse would fail). */
static void pg_py_scan_structure(const char *file_path, unsigned char **doc_out,
                                 unsigned char **mg_out, int *maxrow_out)
{
    *doc_out = NULL;
    *mg_out = NULL;
    *maxrow_out = 0;
    if (!file_path || !*file_path) return;

    size_t len = 0;
    char *src = pg_read_all(file_path, &len);
    if (!src) return;
    if (memchr(src, '\0', len)) { free(src); return; }
    /* UTF-8 BOM: the reference read_text(encoding="utf-8-sig") strips it */
    size_t off = 0;
    if (len >= 3 && (unsigned char)src[0] == 0xef && (unsigned char)src[1] == 0xbb &&
        (unsigned char)src[2] == 0xbf)
        off = 3;

    int maxrow = 1;
    for (size_t i = off; i < len; i++)
        if (src[i] == '\n') maxrow++;

    unsigned char *doc = calloc((size_t)maxrow + 2, 1);
    unsigned char *mg = calloc((size_t)maxrow + 2, 1);
    size_t ntok = 0;
    pg_pytok_t *toks = pg_py_tokenize(src + off, len - off, &ntok);
    if (doc && mg && toks) {
        if (!pg_py_declares_non_utf8(src + off, len - off))
            pg_py_mark_docstrings(src + off, toks, ntok, doc, maxrow);
        pg_py_mark_main_guard(src + off, toks, ntok, mg, maxrow);
    }
    free(toks);
    free(src);
    *doc_out = doc;
    *mg_out = mg;
    *maxrow_out = maxrow;
}

/* ── severity helpers (reference: plugins_install_scan_context + _filter) ── */

static const char *pg_sev_step_down(const char *sev)
{
    if (strcmp(sev, "critical") == 0) return "high";
    if (strcmp(sev, "high") == 0) return "medium";
    return sev;
}

/* is_agent_facing: the prose IS the payload for these shapes. */
static const char *const PG_AGENT_FACING_CATEGORIES[] = {
    "injection", "credential_exposure", NULL
};
static const char *const PG_AGENT_FACING_IDS[] = {
    "context_exfil", "send_to_url", "md_image_exfil", "md_link_exfil",
    "ssh_backdoor", "curl_pipe_shell", "wget_pipe_shell", "curl_pipe_python",
    "agent_config_mod", "agent_config_mod_shell", "agent_config_contract",
    "agent_config_ref", "slermes_config_mod", "slermes_config_mod_shell",
    "slermes_config_ref", "other_agent_config_mod",
    "other_agent_config_mod_shell", "other_agent_config_ref", NULL
};

static int pg_is_agent_facing(const pg_finding_t *f)
{
    if (str_in(PG_AGENT_FACING_CATEGORIES, f->category)) return 1;
    return str_in(PG_AGENT_FACING_IDS, f->pattern_id);
}

static const char *pg_comment_severity(const pg_finding_t *f)
{
    const char *sev = strcmp(f->severity, "critical") == 0 ? "high"
                    : strcmp(f->severity, "high") == 0     ? "medium"
                                                           : f->severity;
    return pg_is_agent_facing(f) ? sev : pg_sev_step_down(sev);
}

/* _docstring_cap: the comment cap floored at high, so a critical docstring
 * finding stays visible (caution) and is never an un-overridable dangerous. */
static const char *pg_docstring_cap(const pg_finding_t *f)
{
    if (strcmp(f->severity, "critical") == 0) return "high";
    return pg_comment_severity(f);
}

static const char *pg_base_name(const char *p)
{
    const char *b = strrchr(p, '/');
    const char *c = strrchr(p, '\\');
    if (c && (!b || c > b)) b = c;
    return b ? b + 1 : p;
}

static int pg_is_defensive_documentation(const pg_finding_t *f, const char *rel_path,
                                         int line_is_docstring)
{
    if (strcasecmp(pg_base_name(rel_path), "changelog.md") == 0) return 1;
    if (line_is_docstring) return 1;
    char ext[32];
    pg_ext_of(rel_path, ext, sizeof ext);
    const char *prefix = NULL;
    if (strcmp(ext, ".py") == 0 || strcmp(ext, ".sh") == 0 ||
        strcmp(ext, ".bash") == 0 || strcmp(ext, ".rb") == 0 ||
        strcmp(ext, ".pl") == 0 || strcmp(ext, ".r") == 0 ||
        strcmp(ext, ".jl") == 0)
        prefix = "#";
    else if (strcmp(ext, ".js") == 0 || strcmp(ext, ".ts") == 0 ||
             strcmp(ext, ".php") == 0)
        prefix = "//";
    if (!prefix || !f->match[0]) return 0;
    const char *m = f->match;
    while (*m == ' ' || *m == '\t' || *m == '\r') m++;
    if (strncmp(m, prefix, strlen(prefix)) != 0) return 0;
    if (prefix[0] == '#' && (m[1] == '!' || m[1] == ':')) return 0;
    return 1;
}

/* DOC_PROSE_EXTENSIONS + is_doc_prose: a documentation file the loader never
 * executes and the agent never runs as a skill. .txt/.md reports are the same
 * inert surface as a comment, so a command/path-shaped finding there steps down
 * once (`prose_cap`); agent-facing shapes keep full severity. */
static int pg_is_doc_prose(const char *rel_path)
{
    char ext[32];
    pg_ext_of(rel_path, ext, sizeof ext);
    if (!(strcmp(ext, ".md") == 0 || strcmp(ext, ".txt") == 0 ||
          strcmp(ext, ".rst") == 0 || strcmp(ext, ".html") == 0))
        return 0;
    const char *base = pg_base_name(rel_path);
    if (strcasecmp(base, "skill.md") == 0 || strcasecmp(base, "after-install.md") == 0)
        return 0;
    /* A bundled skills/ (or optional-skills/) tree IS instructions: no prose cap. */
    size_t dirlen = (size_t)(base - rel_path);
    const char *part = rel_path;
    while (part < rel_path + dirlen) {
        size_t l = 0;
        while (part + l < rel_path + dirlen && part[l] != '/' && part[l] != '\\') l++;
        if ((l == 6 && strncasecmp(part, "skills", 6) == 0) ||
            (l == 15 && strncasecmp(part, "optional-skills", 15) == 0))
            return 0;
        part += l;
        while (part < rel_path + dirlen && (part[0] == '/' || part[0] == '\\')) part++;
        if (part >= rel_path + dirlen) break;
    }
    return 1;
}

/* DOC_PROSE_DEMOTIONS: two critical families that describe the author's own
 * dev workflow when they appear in documentation. */
static const char *pg_doc_prose_demotion(const char *pattern_id)
{
    if (strcmp(pattern_id, "agent_config_mod") == 0) return "high";
    if (strcmp(pattern_id, "hardcoded_secret") == 0) return "high";
    return NULL;
}

/* MAIN_GUARD_DEMOTIONS: only the generic sample-token pattern, only a critical,
 * only inside the module's own self-test block. */
static const char *pg_main_guard_demotion(const char *pattern_id)
{
    if (strcmp(pattern_id, "hardcoded_secret") == 0) return "high";
    return NULL;
}

/* PoP: _filter_findings @ slermes_cli/plugins_install_scan.py:_filter_findings */
void plugin_guard__filter_findings(const pg_finding_list_t *in,
                                   const char *rel_path,
                                   const char *file_path,
                                   pg_finding_list_t *out)
{
    char ext[32];
    pg_ext_of(rel_path, ext, sizeof ext);
    int is_code = str_in(PG_CODE_FILE_EXTENSIONS, ext);
    int is_python = 0;
    if (file_path && *file_path) {
        char fext[32];
        pg_ext_of(file_path, fext, sizeof fext);
        is_python = strcmp(fext, ".py") == 0;
    }

    int doc_prose = pg_is_doc_prose(rel_path);
    unsigned char *doc_lines = NULL, *main_lines = NULL;
    int maxrow = 0;
    if (is_python && in->n > 0)
        pg_py_scan_structure(file_path, &doc_lines, &main_lines, &maxrow);

    memset(out, 0, sizeof *out);
    for (int i = 0; i < in->n; i++) {
        pg_finding_t f = in->f[i]; /* copy; severity may be remapped */
        if (is_code &&
            plugin_guard__pattern_exempt_on_code(f.pattern_id))
            continue;
        const char *remapped = pg_remap_severity(f.pattern_id);
        if (remapped)
            snprintf(f.severity, sizeof f.severity, "%s", remapped);

        if (doc_prose) {
            const char *forced = pg_doc_prose_demotion(f.pattern_id);
            if (forced) {
                char sev[16];
                snprintf(sev, sizeof sev, "%s", forced);
                snprintf(f.severity, sizeof f.severity, "%s", sev);
            } else if (!pg_is_agent_facing(&f)) {
                char sev[16];
                snprintf(sev, sizeof sev, "%s", pg_sev_step_down(f.severity));
                snprintf(f.severity, sizeof f.severity, "%s", sev);
            }
        }

        int line_ok = f.line > 0 && f.line <= maxrow;
        int line_is_doc = line_ok && doc_lines && doc_lines[f.line];
        if (pg_is_defensive_documentation(&f, rel_path, line_is_doc)) {
            const char *capped = line_is_doc ? pg_docstring_cap(&f)
                                             : pg_comment_severity(&f);
            char sev[16];
            snprintf(sev, sizeof sev, "%s", capped);
            snprintf(f.severity, sizeof f.severity, "%s", sev);
        }
        const char *guard = pg_main_guard_demotion(f.pattern_id);
        if (guard && strcmp(f.severity, "critical") == 0 && line_ok &&
            main_lines && main_lines[f.line]) {
            char sev[16];
            snprintf(sev, sizeof sev, "%s", guard);
            snprintf(f.severity, sizeof f.severity, "%s", sev);
        }
        pg_add_finding(out, f.pattern_id, f.severity, f.category, f.file,
                       f.line, f.match, f.description);
    }
    free(doc_lines);
    free(main_lines);
}


const char *plugin_guard_determine_verdict(const pg_finding_list_t *findings)
{
    /* skills_guard._determine_verdict: critical->dangerous, high->caution */
    for (int i = 0; i < findings->n; i++)
        if (strcmp(findings->f[i].severity, "critical") == 0)
            return "dangerous";
    for (int i = 0; i < findings->n; i++)
        if (strcmp(findings->f[i].severity, "high") == 0)
            return "caution";
    return "safe";
}

/* walk helper: collect regular files under root, sorted by relative path */
typedef struct { char rel[1024]; char abs[2048]; off_t size; } pg_file_t;

static int cmp_files(const void *a, const void *b)
{
    return strcmp(((const pg_file_t *)a)->rel, ((const pg_file_t *)b)->rel);
}

static void walk(const char *root, const char *prefix, pg_file_t **arr,
                 size_t *n, size_t *cap)
{
    char dirpath[2048];
    if (prefix[0])
        snprintf(dirpath, sizeof dirpath, "%s/%s", root, prefix);
    else
        snprintf(dirpath, sizeof dirpath, "%s", root);
    DIR *d = opendir(dirpath);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        char rel[1024];
        if (prefix[0])
            snprintf(rel, sizeof rel, "%s/%s", prefix, e->d_name);
        else
            snprintf(rel, sizeof rel, "%s", e->d_name);
        char absp[2048];
        snprintf(absp, sizeof absp, "%s/%s", root, rel);
        struct stat st;
        if (lstat(absp, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            const char *parts[1] = { e->d_name };
            if (plugin_guard__is_excluded(parts, 1)) continue;
            walk(root, rel, arr, n, cap);
        } else if (S_ISREG(st.st_mode)) {
            if (*n >= *cap) {
                *cap = *cap ? *cap * 2 : 64;
                *arr = realloc(*arr, *cap * sizeof **arr);
            }
            pg_file_t *f = &(*arr)[(*n)++];
            snprintf(f->rel, sizeof f->rel, "%s", rel);
            snprintf(f->abs, sizeof f->abs, "%s", absp);
            f->size = st.st_size;
        }
    }
    closedir(d);
}

/* ── bytecode findings: _bytecode_findings / _tracked_bytecode ────────────
 *
 * A committed .pyc runs in place of the .py this scanner read (CPython prefers
 * an existing, possibly unchecked-hash bytecode file), so it is the same
 * reviewable-but-unscannable tier as a bundled binary. Two sources count:
 * bytecode outside __pycache__ (CPython 3 never writes it there, so it was
 * shipped even when the tree is not a checkout) and bytecode the checkout
 * tracks -- `slermes plugins validate` imports before it scans, so an untracked
 * __pycache__ that run wrote is not shipped content; only the git index says
 * what the pinned commit carries. */

static int pg_is_bytecode(const char *rel)
{
    size_t n = strlen(rel);
    if (n < 4) return 0;
    return strcmp(rel + n - 4, ".pyc") == 0 || strcmp(rel + n - 4, ".pyo") == 0;
}

static int pg_cmp_str(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void pg_push_str(char ***arr, size_t *n, size_t *cap, const char *s)
{
    if (*n >= *cap) {
        *cap = *cap ? *cap * 2 : 16;
        *arr = realloc(*arr, *cap * sizeof **arr);
    }
    size_t l = strlen(s) + 1;
    (*arr)[*n] = malloc(l);
    memcpy((*arr)[*n], s, l);
    (*n)++;
}

/* popen() runs the command through cmd.exe on Windows and sh elsewhere, so
 * both the quoting and the quiet-cd-failure redirection differ. */
#ifdef _WIN32
#define PG_POPEN_REDIRECT "2>nul <nul"
static void pg_sh_quote(const char *s, char *out, size_t outsz)
{
    size_t o = 0;
    if (o + 1 < outsz) out[o++] = '"';
    for (; *s && o + 2 < outsz; s++)
        if (*s != '"') out[o++] = *s;
    if (o + 1 < outsz) out[o++] = '"';
    out[o] = '\0';
}
#else
#define PG_POPEN_REDIRECT "2>/dev/null < /dev/null"
static void pg_sh_quote(const char *s, char *out, size_t outsz)
{
    size_t o = 0;
    if (o + 1 < outsz) out[o++] = '\'';
    for (; *s && o + 5 < outsz; s++) {
        if (*s == '\'') {
            memcpy(out + o, "'\\''", 4);
            o += 4;
        } else {
            out[o++] = *s;
        }
    }
    if (o + 1 < outsz) out[o++] = '\'';
    out[o] = '\0';
}
#endif

/* _tracked_bytecode: `git ls-files -z -- *.pyc *.pyo`, empty on any failure
 * (not a checkout, no git, timeout) exactly like the check=True call. */
static void pg_tracked_bytecode(const char *dir, char ***rels, size_t *n,
                                size_t *cap)
{
    char qdir[2100], cmd[4300];
    pg_sh_quote(dir, qdir, sizeof qdir);
#ifdef _WIN32
    snprintf(cmd, sizeof cmd,
             "git -c core.fsmonitor=false -C %s ls-files -z -- \"*.pyc\" "
             "\"*.pyo\" " PG_POPEN_REDIRECT, qdir);
#else
    snprintf(cmd, sizeof cmd,
             "git -c core.fsmonitor=false -C %s ls-files -z -- '*.pyc' '*.pyo' "
             PG_POPEN_REDIRECT, qdir);
#endif
    FILE *p = popen(cmd, "r");
    if (!p) return;
    char *buf = NULL;
    size_t len = 0, bcap = 0, r;
    char chunk[4096];
    while ((r = fread(chunk, 1, sizeof chunk, p)) > 0) {
        if (len + r + 1 > bcap) {
            bcap = (len + r + 1) * 2;
            buf = realloc(buf, bcap);
        }
        memcpy(buf + len, chunk, r);
        len += r;
    }
    int status = pclose(p);
    if (status != 0 || !buf) {   /* check=True: a failing git contributes nothing */
        free(buf);
        return;
    }
    size_t s = 0;
    for (size_t i = 0; i <= len; i++) {
        if (i == len || buf[i] == '\0') {
            if (i > s) pg_push_str(rels, n, cap, buf + s);
            s = i + 1;
        }
    }
    free(buf);
}

static void pg_bytecode_findings(const char *plugin_dir, pg_finding_list_t *out)
{
    char **rels = NULL;
    size_t n = 0, cap = 0;

    pg_file_t *files = NULL;
    size_t nf = 0, fcap = 0;
    walk(plugin_dir, "", &files, &nf, &fcap);
    for (size_t i = 0; i < nf; i++)
        if (pg_is_bytecode(files[i].rel)) pg_push_str(&rels, &n, &cap, files[i].rel);
    free(files);

    pg_tracked_bytecode(plugin_dir, &rels, &n, &cap);
    if (n) qsort(rels, n, sizeof *rels, pg_cmp_str);
    for (size_t i = 0; i < n; i++) {
        if (i && strcmp(rels[i], rels[i - 1]) == 0) continue;
        pg_add_finding(out, "bytecode_file", "high", "structural", rels[i], 0,
                       "committed bytecode",
                       "committed Python bytecode runs in place of the scanned "
                       "source (catalog rule 17)");
    }
    for (size_t i = 0; i < n; i++) free(rels[i]);
    free(rels);
}

/* PoP: _check_plugin_structure @ tools/plugin_guard.py:_check_plugin_structure */
pg_finding_list_t *plugin_guard__check_plugin_structure(const char *dir)
{
    pg_finding_list_t *out = calloc(1, sizeof *out);
    pg_bytecode_findings(dir, out);

    int file_count = 0;
    long total_size = 0;

    pg_file_t *files = NULL;
    size_t n = 0, cap = 0;
    walk(dir, "", &files, &n, &cap);

    for (size_t i = 0; i < n; i++) {
        file_count++;
        long size = (long)files[i].size;
        total_size += size;

        if (size > (long)PG_MAX_PLUGIN_SINGLE_FILE_KB * 1024) {
            char match[64], desc[192];
            snprintf(match, sizeof match, "%ldKB", size / 1024);
            snprintf(desc, sizeof desc, "file is %ldKB (limit: %dKB)",
                     size / 1024, PG_MAX_PLUGIN_SINGLE_FILE_KB);
            pg_add_finding(out, "oversized_file", "medium", "structural",
                           files[i].rel, 0, match, desc);
        }
        char ext[32];
        pg_ext_of(files[i].abs, ext, sizeof ext);
        if (str_in(PG_SUSPICIOUS_BINARY_EXTENSIONS, ext)) {
            char match[64], desc[192];
            snprintf(match, sizeof match, "binary: %s", ext);
            snprintf(desc, sizeof desc,
                     "binary/executable file (%s) bundled in plugin "
                     "(cannot be scanned)", ext);
            pg_add_finding(out, "binary_file", "high", "structural",
                           files[i].rel, 0, match, desc);
        }
    }

    if (file_count > PG_MAX_PLUGIN_FILE_COUNT) {
        char match[64], desc[192];
        snprintf(match, sizeof match, "%d files", file_count);
        snprintf(desc, sizeof desc, "plugin has %d files (limit: %d)",
                 file_count, PG_MAX_PLUGIN_FILE_COUNT);
        pg_add_finding(out, "too_many_files", "medium", "structural",
                       "(directory)", 0, match, desc);
    }
    if (total_size > (long)PG_MAX_PLUGIN_TOTAL_SIZE_KB * 1024) {
        char match[64], desc[192];
        snprintf(match, sizeof match, "%ldKB", total_size / 1024);
        snprintf(desc, sizeof desc, "plugin is %ldKB total (limit: %dKB)",
                 total_size / 1024, PG_MAX_PLUGIN_TOTAL_SIZE_KB);
        pg_add_finding(out, "oversized_bundle", "medium", "structural",
                       "(directory)", 0, match, desc);
    }

    free(files);
    return out;
}

/* PoP: scan_plugin @ tools/plugin_guard.py:scan_plugin */
pg_plugin_scan_result_t *plugin_guard_scan_plugin(const char *plugin_dir,
                                                  const char *source)
{
    pg_plugin_scan_result_t *r = calloc(1, sizeof *r);
    pg_finding_list_t all = {0};

    struct stat st;
    if (stat(plugin_dir, &st) == 0 && S_ISDIR(st.st_mode)) {
        pg_finding_list_t *struct_f =
            plugin_guard__check_plugin_structure(plugin_dir);
        for (int i = 0; i < struct_f->n; i++)
            pg_add_finding(&all, struct_f->f[i].pattern_id,
                           struct_f->f[i].severity, struct_f->f[i].category,
                           struct_f->f[i].file, struct_f->f[i].line,
                           struct_f->f[i].match, struct_f->f[i].description);
        free(struct_f->f);
        free(struct_f);

        /* content scan: sorted rglob of regular files */
        pg_file_t *files = NULL;
        size_t n = 0, cap = 0;
        walk(plugin_dir, "", &files, &n, &cap);
        qsort(files, n, sizeof *files, cmp_files);
        for (size_t i = 0; i < n; i++) {
            pg_finding_list_t raw = {0};
            pg_scan_file(files[i].abs, files[i].rel, &raw);
            pg_finding_list_t filtered;
            plugin_guard__filter_findings(&raw, files[i].rel, files[i].abs,
                                          &filtered);
            for (int k = 0; k < filtered.n; k++)
                pg_add_finding(&all, filtered.f[k].pattern_id,
                               filtered.f[k].severity,
                               filtered.f[k].category, filtered.f[k].file,
                               filtered.f[k].line, filtered.f[k].match,
                               filtered.f[k].description);
            free(raw.f);
            free(filtered.f);
        }
        free(files);
    }

    snprintf(r->verdict, sizeof r->verdict, "%s",
             plugin_guard_determine_verdict(&all));

    /* summary must be built while all.f is alive (category pointers) */
    /* Path(dir).name: strip trailing slashes, take the last component */
    char dirbuf[2048];
    snprintf(dirbuf, sizeof dirbuf, "%s", plugin_dir);
    size_t dl = strlen(dirbuf);
    while (dl > 1 && dirbuf[dl - 1] == '/') dirbuf[--dl] = '\0';
    const char *base = strrchr(dirbuf, '/');
    base = base ? base + 1 : dirbuf;
    snprintf(r->skill_name, sizeof r->skill_name, "%s", base);
    snprintf(r->source, sizeof r->source, "%s",
             source && *source ? source : base);
    snprintf(r->trust_level, sizeof r->trust_level, "community");

    if (all.n > 0) {
        /* categories set -> sorted unique join */
        const char *cats[64];
        int ncats = 0;
        for (int i = 0; i < all.n; i++) {
            int seen = 0;
            for (int k = 0; k < ncats; k++)
                if (strcmp(cats[k], all.f[i].category) == 0) { seen = 1; break; }
            if (!seen && ncats < 64) cats[ncats++] = all.f[i].category;
        }
        /* insertion sort (small n) */
        for (int i = 1; i < ncats; i++) {
            const char *key = cats[i];
            int j = i - 1;
            while (j >= 0 && strcmp(cats[j], key) > 0) { cats[j + 1] = cats[j]; j--; }
            cats[j + 1] = key;
        }
        char joined[256] = "";
        for (int i = 0; i < ncats; i++) {
            if (i) strncat(joined, ", ", sizeof joined - strlen(joined) - 1);
            strncat(joined, cats[i], sizeof joined - strlen(joined) - 1);
        }
        snprintf(r->summary, sizeof r->summary,
                 "%s: %s \xe2\x80\x94 %d finding(s) in %s",
                 r->skill_name, r->verdict, all.n, joined);
    } else {
        snprintf(r->summary, sizeof r->summary,
                 "%s: clean scan, no threats detected", r->skill_name);
    }

    r->findings = calloc((size_t)(all.n ? all.n : 1), sizeof *r->findings);
    if (all.n)
        memcpy(r->findings, all.f, (size_t)all.n * sizeof *r->findings);
    r->finding_count = all.n;
    free(all.f);
    return r;
}

void plugin_guard_scan_result_free(pg_plugin_scan_result_t *r)
{
    if (!r) return;
    free(r->findings);
    free(r);
}

/* PoP: should_allow_plugin_install @ tools/plugin_guard.py:should_allow_plugin_install */
void should_allow_plugin_install(const pg_plugin_scan_result_t *result,
                                 int force, int *allowed, char *reason,
                                 size_t reason_sz)
{
    /* allowed: 1 = proceed, 0 = blocked, -1 = needs confirmation (None) */
    if (strcmp(result->verdict, "safe") == 0) {
        if (allowed) *allowed = 1;
        snprintf(reason, reason_sz, "Allowed (clean scan)");
    } else if (strcmp(result->verdict, "caution") == 0) {
        if (force) {
            if (allowed) *allowed = 1;
            snprintf(reason, reason_sz,
                     "Force-installed despite caution verdict (%d findings)",
                     result->finding_count);
        } else {
            if (allowed) *allowed = -1;
            snprintf(reason, reason_sz,
                     "Requires confirmation (caution verdict, %d findings)",
                     result->finding_count);
        }
    } else {
        if (allowed) *allowed = 0;
        /* _dangerous_findings_summary: "<n> critical of <n> findings (a, b)" */
        int ncrit = 0, nids = 0;
        const char *ids[64];
        for (int i = 0; i < result->finding_count; i++) {
            const pg_finding_t *f = &result->findings[i];
            if (strcmp(f->severity, "critical") != 0) continue;
            ncrit++;
            int seen = 0;
            for (int k = 0; k < nids; k++)
                if (strcmp(ids[k], f->pattern_id) == 0) { seen = 1; break; }
            if (!seen && nids < 64) ids[nids++] = f->pattern_id;
        }
        /* sorted({...}): sorted unique pattern ids */
        for (int a = 1; a < nids; a++) {
            const char *key = ids[a];
            int b = a - 1;
            while (b >= 0 && strcmp(ids[b], key) > 0) { ids[b + 1] = ids[b]; b--; }
            ids[b + 1] = key;
        }
        char names[1024] = "";
        if (nids) {
            size_t used = (size_t)snprintf(names, sizeof names, " (");
            for (int k = 0; k < nids && used < sizeof names - 1; k++)
                used += (size_t)snprintf(names + used, sizeof names - used,
                                         "%s%s", k ? ", " : "", ids[k]);
            if (used < sizeof names - 1)
                snprintf(names + used, sizeof names - used, ")");
        }
        snprintf(reason, reason_sz,
                 "Blocked (dangerous verdict, %d critical of %d findings%s). "
                 "--force does not override a dangerous verdict.",
                 ncrit, result->finding_count, names);
    }
}
