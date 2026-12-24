/*
 * swarm_ports_tools.c — C11 ports of fourteen pure helpers from the tool
 * layer: extension sniffing, clarify recommendation labels, image dimension
 * sniffing, fuzzy line-block spans, ANSI stripping, memory entry splitting,
 * toolset name validation, doctor-output normalisation, per-session approval
 * state, key-token parsing and action-result envelopes.
 *
 * Everything here is pure with respect to the outside world: values in,
 * values out. Where the Python original shells out, the fork/exec stays in the
 * caller and the child's stdout is handed in (see cc1788_doctor_json, which
 * consumes exactly the text the JSON-output helper used to parse). The two
 * stateful lookups (session YOLO, session/permanent grants) take their
 * mutations through the setters at the bottom of the file; the Python versions
 * hold a re-entrant lock around those stores, so callers here serialise.
 *
 * Ownership: returned char * are malloc'd; char ** arrays are malloc'd arrays
 * of malloc'd strings (free with swarm_ports_free_list); long * span arrays
 * hold matched (start, end) pairs (free with swarm_ports_free_spans). NULL
 * means "absent" wherever Python returns None.
 */
#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include "toolsets.h"

/* ECMA-48 sequence stripper owned by the shared ANSI library
 * (lib/libansi/ansi_strip.c); declared here instead of pulling that
 * library's header into every tool TU. */
char *strip_ansi(const char *text);

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void swarm_ports_free_list(char **list, size_t n);
void swarm_ports_free_spans(long *spans);

/* ------------------------------------------------------------------ */
/* local primitives                                                    */
/* ------------------------------------------------------------------ */

static char *sp_dup(const char *s) { return slermes_strdup(s); }

static char *sp_dup_or_empty(const char *s) {
    return s ? slermes_strdup(s) : slermes_strdup("");
}

static bool sp_streq(const char *a, const char *b) {
    return a && b && strcmp(a, b) == 0;
}

/* ASCII case-insensitive equality (the recommendation label is ASCII; other
 * bytes compare exactly). */
static bool sp_strcase_eq(const char *a, const char *b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

/* Lower-case copy of the n bytes at p. */
static char *sp_lower_range(const char *p, size_t n) {
    char *out = malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)p[i];
        out[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
    }
    out[n] = '\0';
    return out;
}

static char *sp_lower_dup(const char *s) { return sp_lower_range(s, strlen(s)); }

/* Python str.strip(), copied out. */
static char *sp_trim_dup(const char *s) {
    if (!s) return slermes_strdup("");
    const char *a = s, *b = s + strlen(s);
    while (a < b && isspace((unsigned char)*a)) a++;
    while (b > a && isspace((unsigned char)*(b - 1))) b--;
    return slermes_strndup_n(a, (size_t)(b - a));
}

/* Bounds of s[0..len) after stripping leading/trailing whitespace. */
static void sp_trim_bounds(const char *s, size_t len, size_t *out_a, size_t *out_b) {
    size_t a = 0, b = len;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    *out_a = a;
    *out_b = b;
}

static bool sp_in_list(const char *s, const char *const *list) {
    for (size_t i = 0; list[i]; i++)
        if (strcmp(s, list[i]) == 0) return true;
    return false;
}

/* Grow-on-demand array of owned strings, always NUL-terminated. */
typedef struct {
    char **v;
    size_t n;
    size_t cap;
} sp_strvec;

static bool sp_strvec_push(sp_strvec *sv, char *owned) {
    if (sv->n + 1 >= sv->cap) {
        size_t cap = sv->cap ? sv->cap * 2 : 8;
        char **nv = realloc(sv->v, cap * sizeof(char *));
        if (!nv) return false;
        sv->v = nv;
        sv->cap = cap;
    }
    sv->v[sv->n++] = owned;
    sv->v[sv->n] = NULL;
    return true;
}

static void sp_strvec_free(sp_strvec *sv) { swarm_ports_free_list(sv->v, sv->n); }

void swarm_ports_free_list(char **list, size_t n) {
    if (!list) return;
    for (size_t i = 0; i < n; i++) free(list[i]);
    free(list);
}

void swarm_ports_free_spans(long *spans) { free(spans); }

/* ------------------------------------------------------------------ */
/* tools/binary_extensions.py: has_binary_extension                    */
/* ------------------------------------------------------------------ */

static const char *const SP_BINARY_EXTENSIONS[] = {
    ".png", ".jpg", ".jpeg", ".gif", ".bmp", ".ico", ".webp", ".tiff", ".tif",
    ".mp4", ".mov", ".avi", ".mkv", ".webm", ".wmv", ".flv", ".m4v", ".mpeg", ".mpg",
    ".mp3", ".wav", ".ogg", ".flac", ".aac", ".m4a", ".wma", ".aiff", ".opus",
    ".zip", ".tar", ".gz", ".bz2", ".7z", ".rar", ".xz", ".z", ".tgz", ".iso",
    ".exe", ".dll", ".so", ".dylib", ".bin", ".o", ".a", ".obj", ".lib", ".app",
    ".msi", ".deb", ".rpm",
    ".doc", ".docx", ".xls", ".xlsx", ".ppt", ".pptx", ".odt", ".ods", ".odp",
    ".ttf", ".otf", ".woff", ".woff2", ".eot",
    ".pyc", ".pyo", ".class", ".jar", ".war", ".ear", ".node", ".wasm", ".rlib",
    ".sqlite", ".sqlite3", ".db", ".mdb", ".idx",
    ".psd", ".ai", ".eps", ".sketch", ".fig", ".xd", ".blend", ".3ds", ".max",
    ".swf", ".fla", ".lockb", ".dat", ".data",
    NULL
};

static const char *const SP_SQLITE_EXTENSIONS[] = { ".db", ".sqlite", ".sqlite3", NULL };

/* Lower-cased final ".suffix" of path ("" when there is no dot). */
static char *sp_lower_suffix(const char *path) {
    const char *dot = path ? strrchr(path, '.') : NULL;
    return dot ? sp_lower_dup(dot) : slermes_strdup("");
}

/* The database suffix a lower-cased SQLite sidecar suffix hangs off
 * (".db-wal" -> ".db"), or NULL when it is not a SQLite sidecar. */
static char *sp_strip_sidecar_marker(const char *suffix) {
    static const char *const MARKERS[] = { "-wal", "-shm", "-journal", NULL };
    if (!suffix) return NULL;
    size_t slen = strlen(suffix);
    for (size_t i = 0; MARKERS[i]; i++) {
        size_t mlen = strlen(MARKERS[i]);
        if (slen > mlen && strcmp(suffix + slen - mlen, MARKERS[i]) == 0) {
            char *base = slermes_strndup_n(suffix, slen - mlen);
            if (base && sp_in_list(base, SP_SQLITE_EXTENSIONS)) return base;
            free(base);
        }
    }
    return NULL;
}

/* PoP: wc_has_binary_extension @ tools/binary_extensions.py:has_binary_extension */
/* Case-insensitive check on the final suffix; a SQLite sidecar counts as its
 * database's extension (only SQLite suffixes are stripped, so "x.docx-wal"
 * stays unrecognised). Pure string, no I/O. */
bool wc_has_binary_extension(const char *path) {
    char *suffix = sp_lower_suffix(path);
    if (!suffix) return false;
    char *base = sp_strip_sidecar_marker(suffix);
    bool found = sp_in_list(base ? base : suffix, SP_BINARY_EXTENSIONS);
    free(base);
    free(suffix);
    return found;
}

/* ------------------------------------------------------------------ */
/* tools/clarify_tool.py: strip_recommended / mark_recommended         */
/* ------------------------------------------------------------------ */

static const char *const SP_RECOMMENDED_LABEL = "(Recommended)";

/* PoP: strip_recommended @ tools/clarify_tool.py:strip_recommended */
/* Remove the recommendation label so presentation never leaks into a
 * user_response. */
char *strip_recommended(const char *text) {
    char *s = sp_trim_dup(text ? text : "");
    if (!s) return NULL;
    size_t llen = strlen(SP_RECOMMENDED_LABEL);
    size_t slen = strlen(s);
    if (slen >= llen && sp_strcase_eq(s + slen - llen, SP_RECOMMENDED_LABEL)) {
        s[slen - llen] = '\0';
        char *trimmed = sp_trim_dup(s);
        free(s);
        return trimmed;
    }
    return s;
}

/* PoP: mark_recommended @ tools/clarify_tool.py:mark_recommended */
/* Suffix the first choice (the schema says best-first) with the label;
 * idempotent, and a lone choice is left untouched (nothing to prefer it
 * over). Returns a fresh array of `count` heap strings, or NULL on allocation
 * failure. */
char **mark_recommended(char **choices, size_t count) {
    if (!choices) count = 0;
    char **out = calloc(count ? count : 1, sizeof(char *));
    if (!out) return NULL;
    if (count < 2) {
        for (size_t i = 0; i < count; i++)
            out[i] = sp_dup_or_empty(choices ? choices[i] : NULL);
        return out;
    }
    char *first = sp_trim_dup(choices[0] ? choices[0] : "");
    char *stripped = strip_recommended(first);
    bool already = !sp_streq(first, stripped);
    free(stripped);
    if (already) {
        free(first);
        for (size_t i = 0; i < count; i++)
            out[i] = sp_dup_or_empty(choices[i]);
        return out;
    }
    size_t need = strlen(first) + 1 + strlen(SP_RECOMMENDED_LABEL) + 1;
    out[0] = malloc(need);
    if (out[0]) snprintf(out[0], need, "%s %s", first, SP_RECOMMENDED_LABEL);
    free(first);
    for (size_t i = 1; i < count; i++)
        out[i] = sp_dup_or_empty(choices[i]);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use parse: image dimensions from raw bytes           */
/* ------------------------------------------------------------------ */

/* PNG IHDR / first JPEG SOF marker into *out_w, *out_h; 0 when unreadable or
 * non-positive. */
static void sp_image_dims(const unsigned char *raw, size_t len, long *out_w, long *out_h) {
    *out_w = 0;
    *out_h = 0;
    if (!raw) return;

    static const unsigned char PNG_SIG[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
    if (len >= 24 && memcmp(raw, PNG_SIG, 8) == 0) {
        long w = (long)(((unsigned long)raw[16] << 24) | ((unsigned long)raw[17] << 16) |
                        ((unsigned long)raw[18] << 8) | (unsigned long)raw[19]);
        long h = (long)(((unsigned long)raw[20] << 24) | ((unsigned long)raw[21] << 16) |
                        ((unsigned long)raw[22] << 8) | (unsigned long)raw[23]);
        if (w > 0 && h > 0) { *out_w = w; *out_h = h; }
        return;
    }

    if (len > 4 && raw[0] == 0xFF && raw[1] == 0xD8) {
        size_t i = 2;
        while (i + 9 < len) {
            if (raw[i] != 0xFF) { i++; continue; }
            unsigned char marker = raw[i + 1];
            i += 2;
            while (marker == 0xFF && i < len) { marker = raw[i]; i++; }
            if (marker == 0xD8 || marker == 0xD9) continue;
            if (marker == 0xDA || i + 2 > len) break;
            size_t seg = ((size_t)raw[i] << 8) | (size_t)raw[i + 1];
            if (seg < 2 || i + seg > len) break;
            switch (marker) {
                case 0xC0: case 0xC1: case 0xC2: case 0xC3:
                case 0xC5: case 0xC6: case 0xC7: case 0xC9:
                case 0xCA: case 0xCB: case 0xCD: case 0xCE: case 0xCF:
                    if (seg >= 7) {
                        long h = (long)(((size_t)raw[i + 3] << 8) | (size_t)raw[i + 4]);
                        long w = (long)(((size_t)raw[i + 5] << 8) | (size_t)raw[i + 6]);
                        if (w > 0 && h > 0) { *out_w = w; *out_h = h; }
                    }
                    return;
                default:
                    break;
            }
            i += seg;
        }
    }
}

/* PoP: cc1672_image_dimensions_from_bytes_json @ tools/computer_use parse:_image_dimensions_from_bytes */
/* Best-effort PNG/JPEG dimension sniff as {"width","height"} over the decoded
 * image bytes; (0, 0) when unreadable or non-positive. */
char *cc1672_image_dimensions_from_bytes_json(const unsigned char *raw, size_t len) {
    long w = 0, h = 0;
    sp_image_dims(raw, len, &w, &h);
    if (w <= 0 || h <= 0) { w = 0; h = 0; }
    json_t *o = json_new_object();
    if (!o) return NULL;
    json_set(o, "width", json_int(w));
    json_set(o, "height", json_int(h));
    char *out = json_serialize(o);
    json_free(o);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/fuzzy_match.py: _strategy_trimmed_boundary                    */
/* ------------------------------------------------------------------ */

/* Line table: byte offset + length for every '\n'-separated line, including
 * the trailing empty line that splitting always produces. */
typedef struct {
    size_t *start;
    size_t *len;
    size_t n;
} sp_lines;

static bool sp_split_lines(const char *s, sp_lines *L) {
    size_t len = strlen(s), count = 1;
    for (size_t i = 0; i < len; i++)
        if (s[i] == '\n') count++;
    L->start = malloc(count * sizeof(size_t));
    L->len = malloc(count * sizeof(size_t));
    L->n = 0;
    if (!L->start || !L->len) {
        free(L->start);
        free(L->len);
        L->start = L->len = NULL;
        return false;
    }
    size_t pos = 0;
    for (;;) {
        size_t st = pos;
        while (pos < len && s[pos] != '\n') pos++;
        L->start[L->n] = st;
        L->len[L->n] = pos - st;
        L->n++;
        if (pos >= len) break;
        pos++; /* the '\n' itself */
    }
    return true;
}

static void sp_lines_free(sp_lines *L) {
    free(L->start);
    free(L->len);
    L->start = L->len = NULL;
    L->n = 0;
}

/* Join lines [from, to) after stripping whitespace on the first and last line
 * of that block only — the strategy's whole point: interior indentation stays
 * significant. */
static char *sp_boundary_block(const char *s, const sp_lines *L, size_t from, size_t to) {
    if (to <= from) return slermes_strdup("");
    size_t total = 1;
    for (size_t i = from; i < to; i++) {
        size_t a = 0, b = L->len[i];
        if (i == from || i + 1 == to)
            sp_trim_bounds(s + L->start[i], L->len[i], &a, &b);
        total += (b - a) + 1;
    }
    char *out = malloc(total);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = from; i < to; i++) {
        size_t a = 0, b = L->len[i];
        if (i == from || i + 1 == to)
            sp_trim_bounds(s + L->start[i], L->len[i], &a, &b);
        if (i > from) out[o++] = '\n';
        if (b > a) {
            memcpy(out + o, s + L->start[i] + a, b - a);
            o += b - a;
        }
    }
    out[o] = '\0';
    return out;
}

/* PoP: strategy_trimmed_boundary @ tools/fuzzy_match.py:_strategy_trimmed_boundary */
/* Strategy 6: strip whitespace on the first and last lines only, then compare
 * every n-line window of content. Returns a malloc'd array of (start, end)
 * byte-offset pairs with end exclusive and clamped to the content length;
 * NULL with *out_n == 0 when nothing matched. */
long *strategy_trimmed_boundary(const char *content, const char *pattern, size_t *out_n) {
    if (out_n) *out_n = 0;
    if (!out_n) return NULL;
    if (!content) content = "";
    if (!pattern) pattern = "";

    sp_lines CL, PL;
    if (!sp_split_lines(content, &CL)) return NULL;
    if (!sp_split_lines(pattern, &PL)) { sp_lines_free(&CL); return NULL; }

    char *want = sp_boundary_block(pattern, &PL, 0, PL.n);
    if (!want) { sp_lines_free(&CL); sp_lines_free(&PL); return NULL; }

    size_t np = PL.n, clen = strlen(content);
    long *spans = NULL;
    size_t nspans = 0, cap = 0;

    for (size_t i = 0; i + np <= CL.n; i++) {
        char *block = sp_boundary_block(content, &CL, i, i + np);
        if (!block) break;
        bool hit = strcmp(block, want) == 0;
        free(block);
        if (!hit) continue;

        long start = (long)CL.start[i];
        long end = (i + np < CL.n) ? (long)(CL.start[i + np] - 1) : (long)clen;
        if (end > (long)clen) end = (long)clen;

        if (nspans + 2 > cap) {
            size_t ncap = cap ? cap * 2 : 8;
            long *ns = realloc(spans, ncap * sizeof(long));
            if (!ns) break;
            spans = ns;
            cap = ncap;
        }
        spans[2 * nspans] = start;
        spans[2 * nspans + 1] = end;
        nspans++;
    }

    free(want);
    sp_lines_free(&CL);
    sp_lines_free(&PL);

    if (nspans == 0) {
        free(spans);
        *out_n = 0;
        return NULL;
    }
    *out_n = nspans;
    return spans;
}

/* ------------------------------------------------------------------ */
/* tools/ansi_strip.py: strip_ansi                                     */
/* ------------------------------------------------------------------ */

/* PoP: wc_strip_ansi @ tools/ansi_strip.py:strip_ansi */
/* Remove ECMA-48 escape sequences; clean text passes through unchanged (the
 * fast path only scans for ESC or an 8-bit C1 control). The sequence grammar
 * itself lives in the shared ansi_strip library. */
char *wc_strip_ansi(const char *text) {
    if (!text) return slermes_strdup("");
    bool candidate = false;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        if (*p == 0x1b || (*p >= 0x80 && *p <= 0x9f)) { candidate = true; break; }
    }
    if (!candidate) return slermes_strdup(text);
    char *clean = strip_ansi(text);
    return clean ? clean : slermes_strdup(text);
}

/* ------------------------------------------------------------------ */
/* tools/memory_tool_store.py: _parse_entries                          */
/* ------------------------------------------------------------------ */

/* PoP: parse_entries @ tools/memory_tool_store.py:_parse_entries */
/* Stripped, non-empty entries; splits on the FULL delimiter (a UTF-8 section
 * sign wrapped in newlines) so a bare section sign inside an entry survives.
 * Always returns a heap NULL-terminated array (possibly empty). */
char **parse_entries(const char *raw, size_t *out_n) {
    static const char DELIM[] = "\n\xc2\xa7\n";
    if (out_n) *out_n = 0;
    if (!out_n) return NULL;
    if (!raw) raw = "";

    const size_t dlen = sizeof(DELIM) - 1;
    sp_strvec out = { 0 };
    const char *p = raw;

    for (;;) {
        const char *hit = strstr(p, DELIM);
        size_t piece = hit ? (size_t)(hit - p) : strlen(p);
        char *slice = slermes_strndup_n(p, piece);
        char *clean = slice ? sp_trim_dup(slice) : NULL;
        free(slice);
        if (!clean) break;
        if (clean[0]) {
            if (!sp_strvec_push(&out, clean)) { free(clean); break; }
        } else {
            free(clean);
        }
        if (!hit) break;
        p = hit + dlen;
    }

    *out_n = out.n;
    if (!out.v) return calloc(1, sizeof(char *));
    return out.v;
}

/* ------------------------------------------------------------------ */
/* tools/toolsets.py: validate_toolset                                 */
/* ------------------------------------------------------------------ */

/* PoP: cc787_validate_toolset_json @ tools/toolsets.py:validate_toolset */
/* A toolset name is valid when it is the all-or-star alias, a defined or
 * retired toolset (the registry also carries custom ones), a plugin or
 * registry-registered name, or a platform bundle that still resolves to tools.
 * Returns {"name", "valid"}. */
char *cc787_validate_toolset_json(const char *name) {
    const char *n = name ? name : "";
    bool valid = sp_streq(n, "all") || sp_streq(n, "*");

    if (!valid && n[0]) valid = toolsets_get_static(n) != NULL;

    if (!valid && n[0]) {
        size_t cnt = 0;
        char **names = toolsets_get_names(&cnt);
        for (size_t i = 0; i < cnt && !valid; i++)
            if (sp_streq(names[i], n)) valid = true;
        toolsets_free_list(names, cnt);
    }
    if (!valid && strncmp(n, "slermes-", 8) == 0) {
        size_t cnt = 0;
        char **tools = toolsets_resolve(n, true, &cnt);
        if (tools && cnt > 0) valid = true;
        toolsets_free_list(tools, cnt);
    }

    json_t *o = json_new_object();
    if (!o) return NULL;
    json_set(o, "name", json_new_string(n));
    json_set(o, "valid", json_new_bool(valid));
    char *out = json_serialize(o);
    json_free(o);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use permissions: _doctor                             */
/* ------------------------------------------------------------------ */

/* Python str() of a JSON scalar, for the check fields. */
static void sp_str_of(const json_t *v, char *buf, size_t cap) {
    if (!v) { snprintf(buf, cap, "%s", ""); return; }
    switch (v->type) {
        case JSON_STRING:
            snprintf(buf, cap, "%s", v->str_val ? v->str_val : "");
            return;
        case JSON_BOOL:
            snprintf(buf, cap, "%s", v->bool_val ? "True" : "False");
            return;
        case JSON_NULL:
            snprintf(buf, cap, "%s", "None");
            return;
        case JSON_NUMBER: {
            double d = v->num_val;
            if (d == (double)(long long)d) snprintf(buf, cap, "%lld", (long long)d);
            else snprintf(buf, cap, "%g", d);
            return;
        }
        default:
            snprintf(buf, cap, "%s", "");
            return;
    }
}

/* PoP: cc1788_doctor_json @ tools/computer_use permissions:_doctor */
/* Normalise the doctor JSON payload to {"ok": bool, "checks":[{name,status,
 * message}]}; NULL on any parse or shape failure (a failed subprocess and an
 * unreadable payload are the same outcome). Probes that are not objects are
 * skipped, as in the original. */
char *cc1788_doctor_json(const char *doctor_stdout) {
    if (!doctor_stdout || !doctor_stdout[0]) return NULL;
    char *err = NULL;
    json_t *data = json_parse(doctor_stdout, &err);
    if (err) free(err);
    if (!data) return NULL;
    if (data->type != JSON_OBJECT) { json_free(data); return NULL; }

    json_t *checks = json_new_array();
    if (!checks) { json_free(data); return NULL; }

    json_t *probes = json_obj_get(data, "probes");
    if (probes && probes->type == JSON_ARRAY) {
        size_t pn = json_len(probes);
        for (size_t i = 0; i < pn; i++) {
            json_t *p = json_get(probes, i);
            if (!p || p->type != JSON_OBJECT) continue;
            json_t *row = json_new_object();
            if (!row) break;
            char buf[512];
            static const char *const FIELDS[] = { "name", "status", "message", NULL };
            for (size_t f = 0; FIELDS[f]; f++) {
                sp_str_of(json_obj_get(p, FIELDS[f]), buf, sizeof buf);
                json_set(row, FIELDS[f], json_new_string(buf));
            }
            json_append(checks, row);
        }
    }

    json_t *out = json_new_object();
    if (!out) { json_free(checks); json_free(data); return NULL; }
    json_set(out, "ok", json_new_bool(slermes_json_truthy(json_obj_get(data, "ok"))));
    json_set(out, "checks", checks);
    char *text = json_serialize(out);
    json_free(out);
    json_free(data);
    return text;
}

/* ------------------------------------------------------------------ */
/* approval: session YOLO + session/permanent grants                   */
/* ------------------------------------------------------------------ */

/* Process-wide stores. The Python originals guard them with one re-entrant
 * lock; a C caller sharing them across threads must serialise. */
static sp_strvec SP_SESSION_YOLO = { 0 };

typedef struct {
    char *session;
    char *key;
} sp_grant;

static sp_grant *SP_SESSION_GRANTS = NULL;
static size_t SP_SESSION_GRANT_N = 0;
static size_t SP_SESSION_GRANT_CAP = 0;

static sp_strvec SP_PERMANENT_GRANTS = { 0 };

typedef struct {
    char *canonical;
    char *legacy;
} sp_alias_pair;

static sp_alias_pair *SP_ALIASES = NULL;
static size_t SP_ALIAS_N = 0;
static size_t SP_ALIAS_CAP = 0;

/* Only a human may approve that finding, once, so a stored entry for the
 * scan-incomplete description is never pre-approved. */
static const char *const SP_SCAN_INCOMPLETE =
    "command too complex to scan fully; review before running";

/* Enable/disable the YOLO bypass for one session (set semantics). */
void swarm_session_yolo_set(const char *session_key, bool enabled) {
    if (!session_key || !session_key[0]) return;
    for (size_t i = 0; i < SP_SESSION_YOLO.n; i++) {
        if (!sp_streq(SP_SESSION_YOLO.v[i], session_key)) continue;
        if (enabled) return;
        free(SP_SESSION_YOLO.v[i]);
        memmove(&SP_SESSION_YOLO.v[i], &SP_SESSION_YOLO.v[i + 1],
                (SP_SESSION_YOLO.n - i) * sizeof(char *));
        SP_SESSION_YOLO.n--;
        return;
    }
    if (enabled) {
        char *copy = sp_dup(session_key);
        if (copy && !sp_strvec_push(&SP_SESSION_YOLO, copy)) free(copy);
    }
}

/* PoP: wc_yolo @ tools/approval.py:is_session_yolo_enabled */
/* True when the YOLO bypass is enabled for a specific session. */
bool wc_yolo(const char *session_key) {
    if (!session_key || !session_key[0]) return false;
    for (size_t i = 0; i < SP_SESSION_YOLO.n; i++)
        if (sp_streq(SP_SESSION_YOLO.v[i], session_key)) return true;
    return false;
}

/* Record a session-scoped grant (idempotent). */
void swarm_approval_grant_session(const char *session_key, const char *pattern_key) {
    if (!session_key || !session_key[0] || !pattern_key || !pattern_key[0]) return;
    for (size_t i = 0; i < SP_SESSION_GRANT_N; i++) {
        if (sp_streq(SP_SESSION_GRANTS[i].session, session_key) &&
            sp_streq(SP_SESSION_GRANTS[i].key, pattern_key))
            return;
    }
    if (SP_SESSION_GRANT_N + 1 > SP_SESSION_GRANT_CAP) {
        size_t cap = SP_SESSION_GRANT_CAP ? SP_SESSION_GRANT_CAP * 2 : 8;
        sp_grant *ng = realloc(SP_SESSION_GRANTS, cap * sizeof(sp_grant));
        if (!ng) return;
        SP_SESSION_GRANTS = ng;
        SP_SESSION_GRANT_CAP = cap;
    }
    char *s = sp_dup(session_key), *k = sp_dup(pattern_key);
    if (!s || !k) { free(s); free(k); return; }
    SP_SESSION_GRANTS[SP_SESSION_GRANT_N].session = s;
    SP_SESSION_GRANTS[SP_SESSION_GRANT_N].key = k;
    SP_SESSION_GRANT_N++;
}

/* Record a permanent (allowlist) grant (idempotent). */
void swarm_approval_grant_permanent(const char *pattern_key) {
    if (!pattern_key || !pattern_key[0]) return;
    for (size_t i = 0; i < SP_PERMANENT_GRANTS.n; i++)
        if (sp_streq(SP_PERMANENT_GRANTS.v[i], pattern_key)) return;
    char *copy = sp_dup(pattern_key);
    if (copy && !sp_strvec_push(&SP_PERMANENT_GRANTS, copy)) free(copy);
}

/* The canonical description and the historical regex-derived key are two
 * spellings of one approval; register each pair once so stored entries survive
 * a key migration. The Python table is derived from the dangerous-pattern
 * catalogue, so the detection layer injects its pairs here instead of this file
 * duplicating that catalogue. */
void swarm_approval_register_alias(const char *canonical, const char *legacy_key) {
    if (!canonical || !legacy_key) return;
    if (!canonical[0] || !legacy_key[0] || sp_streq(canonical, legacy_key)) return;
    if (SP_ALIAS_N + 1 > SP_ALIAS_CAP) {
        size_t cap = SP_ALIAS_CAP ? SP_ALIAS_CAP * 2 : 16;
        sp_alias_pair *na = realloc(SP_ALIASES, cap * sizeof(sp_alias_pair));
        if (!na) return;
        SP_ALIASES = na;
        SP_ALIAS_CAP = cap;
    }
    char *a = sp_dup(canonical), *b = sp_dup(legacy_key);
    if (!a || !b) { free(a); free(b); return; }
    SP_ALIASES[SP_ALIAS_N].canonical = a;
    SP_ALIASES[SP_ALIAS_N].legacy = b;
    SP_ALIAS_N++;
}

static bool sp_has_session_grant(const char *session_key, const char *key) {
    for (size_t i = 0; i < SP_SESSION_GRANT_N; i++)
        if (sp_streq(SP_SESSION_GRANTS[i].session, session_key) &&
            sp_streq(SP_SESSION_GRANTS[i].key, key))
            return true;
    return false;
}

static bool sp_has_permanent_grant(const char *key) {
    for (size_t i = 0; i < SP_PERMANENT_GRANTS.n; i++)
        if (sp_streq(SP_PERMANENT_GRANTS.v[i], key)) return true;
    return false;
}

/* The canonical key plus every spelling registered against it, one hop in
 * either direction — the bidirectional alias map, flattened. */
typedef struct {
    const char *v[64];
    size_t n;
} sp_key_alias_set;

static void sp_collect_aliases(const char *pattern_key, sp_key_alias_set *out) {
    out->n = 0;
    out->v[out->n++] = pattern_key;
    for (size_t i = 0; i < SP_ALIAS_N; i++) {
        const char *other = NULL;
        if (sp_streq(SP_ALIASES[i].canonical, pattern_key)) other = SP_ALIASES[i].legacy;
        else if (sp_streq(SP_ALIASES[i].legacy, pattern_key)) other = SP_ALIASES[i].canonical;
        if (!other) continue;
        bool seen = false;
        for (size_t k = 0; k < out->n && !seen; k++)
            if (sp_streq(out->v[k], other)) seen = true;
        if (!seen && out->n < 64) out->v[out->n++] = other;
    }
}

/* "permanent", "session" or NULL, from one read of both stores so the decision
 * and its provenance label cannot disagree when a grant is revoked. */
static const char *sp_approval_scope(const char *session_key, const char *pattern_key) {
    if (!pattern_key) return NULL;
    if (strcmp(pattern_key, SP_SCAN_INCOMPLETE) == 0) return NULL;
    sp_key_alias_set aliases;
    sp_collect_aliases(pattern_key, &aliases);
    for (size_t i = 0; i < aliases.n; i++)
        if (sp_has_permanent_grant(aliases.v[i])) return "permanent";
    if (session_key && session_key[0])
        for (size_t i = 0; i < aliases.n; i++)
            if (sp_has_session_grant(session_key, aliases.v[i])) return "session";
    return NULL;
}

/* PoP: cc1320_is_approved_json @ tools/approval.py:is_approved */
/* Session-scoped or permanent approval, reported with the scope it came from:
 * {"session_key", "pattern_key", "approved", "scope"} (scope is null when
 * unapproved). */
char *cc1320_is_approved_json(const char *session_key, const char *pattern_key) {
    const char *scope = sp_approval_scope(session_key, pattern_key);
    json_t *o = json_new_object();
    if (!o) return NULL;
    json_set(o, "session_key", json_new_string(session_key ? session_key : ""));
    json_set(o, "pattern_key", json_new_string(pattern_key ? pattern_key : ""));
    json_set(o, "approved", json_new_bool(scope != NULL));
    json_set(o, "scope", scope ? json_new_string(scope) : json_new_null());
    char *out = json_serialize(o);
    json_free(o);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use parse: _parse_key_combo                          */
/* ------------------------------------------------------------------ */

static const char *const SP_MODIFIER_NAMES[] = {
    "cmd", "command", "shift", "option", "alt", "ctrl", "control", "fn", NULL
};

static const char *sp_key_alias_of(const char *part) {
    if (strcmp(part, "command") == 0) return "cmd";
    if (strcmp(part, "alt") == 0) return "option";
    if (strcmp(part, "control") == 0) return "ctrl";
    return part;
}

static bool sp_is_combo_sep(char c) { return c == '+' || c == '-'; }

/* PoP: _parse_key_combo @ tools/computer_use parse:_parse_key_combo */
/* Parse "cmd+s" / "ctrl-alt-t" into (key, modifiers); the last non-modifier
 * wins. Tokens split on '+'/'-' only, with surrounding whitespace trimmed and
 * the token lower-cased, so an interior space ("ctrl alt t") stays one token,
 * exactly as in the original. Returns the malloc'd key ("s", "f5") or NULL when
 * every token was a modifier, and fills a malloc'd NULL-terminated modifier
 * array of *out_nmods entries (normalised names, in input order). */
char *_parse_key_combo(const char *keys, char ***out_modifiers, size_t *out_nmods) {
    if (out_modifiers) *out_modifiers = NULL;
    if (out_nmods) *out_nmods = 0;
    if (!keys) return NULL;

    sp_strvec mods = { 0 };
    char *key = NULL;
    size_t i = 0, len = strlen(keys);

    for (;;) {
        size_t start = i;
        while (i < len && !sp_is_combo_sep(keys[i])) i++;
        size_t end = i;
        if (i < len) i++; /* skip the separator */

        /* p.strip(): drop the token just when it is all whitespace */
        size_t a = start, b = end;
        while (a < b && isspace((unsigned char)keys[a])) a++;
        while (b > a && isspace((unsigned char)keys[b - 1])) b--;

        if (b > a) {
            char *part = sp_lower_range(keys + a, b - a);
            if (!part) break;
            const char *normalized = sp_key_alias_of(part);
            if (sp_in_list(normalized, SP_MODIFIER_NAMES)) {
                char *copy = sp_dup(normalized);
                if (!copy || !sp_strvec_push(&mods, copy)) { free(copy); free(part); break; }
            } else {
                free(key);
                key = sp_dup(part);
            }
            free(part);
        }
        if (start >= len) break;
    }

    size_t nmods = mods.n;
    char **arr = NULL;
    if (nmods) {
        arr = calloc(nmods + 1, sizeof(char *));
        if (arr) {
            memcpy(arr, mods.v, nmods * sizeof(char *));
            free(mods.v); /* the strings themselves moved into arr */
        } else {
            sp_strvec_free(&mods);
            nmods = 0;
        }
    }
    if (out_modifiers) {
        *out_modifiers = arr;
        if (out_nmods) *out_nmods = nmods;
    } else {
        swarm_ports_free_list(arr, nmods);
        if (out_nmods) *out_nmods = 0;
    }
    return key;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use: action-result envelope                          */
/* ------------------------------------------------------------------ */

/* The structured verdict cua-driver optionally returns. Tristate fields use -1
 * for Python's None (older driver), 0/1 for a decided False/True. */
typedef struct {
    bool present;
    const char *recommended; /* may be NULL */
    const char *reason;      /* may be NULL */
} sp_escalation;

typedef struct {
    bool ok;
    const char *action;
    const char *message;  /* NULL or "" -> omitted */
    int verified;         /* -1 None, 0 False, 1 True */
    const char *effect;   /* NULL -> omitted */
    const char *path;
    int degraded;         /* -1 None */
    const char *delivery_mode;
    const char *code;
    sp_escalation escalation;
    const char *meta_json;    /* raw JSON object text, NULL -> no meta */
    int delivered_chars;      /* -1 absent */
    int requested_chars;      /* -1 absent */
} swarm_action_result_t;

static const char *const SP_HINT_UNVERIFIABLE =
    "Input was delivered but not confirmed. Re-capture and check the result "
    "BEFORE any retry \xe2\x80\x94 do not repeat the input on an escalation "
    "recommendation alone.";

static const char *const SP_HINT_CLIMB =
    "The input likely did not land. Climb one rung following `recommended`: "
    "'px' \xe2\x86\x92 re-issue by coordinate; 'foreground' (or a failed pixel "
    "click) \xe2\x86\x92 re-issue with delivery_mode='foreground' (separate "
    "approval). Do not predict the rung from the app being Electron/Chromium "
    "\xe2\x80\x94 react to this signal.";

static const char *const SP_HINT_SET_VALUE =
    "0 characters landed: this input drops synthetic keystrokes, so no delivery "
    "rung will fix it. Climb to the set_value action on the field's element "
    "index instead \xe2\x80\x94 it is an action, not a delivery mode, and sets "
    "the value through the accessibility API, bypassing event filtering. "
    "Re-capture first if the index is stale.";

static const char *const SP_HINT_TRANSPORT =
    "Transport succeeded but the effect is unproven. Re-capture and confirm "
    "before continuing.";

/* Next ladder step from semantic evidence, in precedence order. Escalation is
 * advisory: it never overrides a confirmed effect nor licenses repeating
 * input. */
static json_t *sp_classify_action(const swarm_action_result_t *r) {
    json_t *v = json_new_object();
    if (!v) return NULL;

    if (sp_streq(r->effect, "confirmed") || r->verified == 1) {
        json_set(v, "decision", json_new_string("done"));
        return v;
    }
    if (sp_streq(r->effect, "unverifiable")) {
        json_set(v, "decision", json_new_string("verify_fresh_state"));
        json_set(v, "hint", json_new_string(SP_HINT_UNVERIFIABLE));
        return v;
    }
    if (sp_streq(r->effect, "suspected_noop") || !r->ok || r->code != NULL) {
        bool typing = sp_streq(r->action, "type") || sp_streq(r->action, "type_text");
        if (typing && sp_streq(r->code, "type_text_incomplete") &&
            r->delivered_chars >= 0 && r->requested_chars >= 0 &&
            r->requested_chars > 0 && r->delivered_chars <= 0) {
            json_set(v, "decision", json_new_string("escalate"));
            json_set(v, "recommended", json_new_string("set_value"));
            json_set(v, "hint", json_new_string(SP_HINT_SET_VALUE));
            return v;
        }
        json_set(v, "decision", json_new_string("escalate"));
        if (r->escalation.present && r->escalation.recommended)
            json_set(v, "recommended", json_new_string(r->escalation.recommended));
        json_set(v, "hint", json_new_string(SP_HINT_CLIMB));
        return v;
    }
    json_set(v, "decision", json_new_string("verify_fresh_state"));
    json_set(v, "hint", json_new_string(SP_HINT_TRANSPORT));
    return v;
}

/* The payload itself: ok/action, then only the structured verdict fields the
 * driver actually returned, then a verdict. */
static json_t *sp_action_payload(const swarm_action_result_t *r) {
    if (!r) return NULL;
    json_t *o = json_new_object();
    if (!o) return NULL;

    json_set(o, "ok", json_new_bool(r->ok));
    json_set(o, "action", json_new_string(r->action ? r->action : ""));
    if (r->message && r->message[0])
        json_set(o, "message", json_new_string(r->message));

    if (r->verified >= 0) json_set(o, "verified", json_new_bool(r->verified == 1));
    if (r->effect) json_set(o, "effect", json_new_string(r->effect));
    if (r->escalation.present) {
        json_t *e = json_new_object();
        if (e) {
            if (r->escalation.recommended)
                json_set(e, "recommended", json_new_string(r->escalation.recommended));
            if (r->escalation.reason)
                json_set(e, "reason", json_new_string(r->escalation.reason));
            json_set(o, "escalation", e);
        }
    }
    if (r->path) json_set(o, "path", json_new_string(r->path));
    if (r->degraded >= 0) json_set(o, "degraded", json_new_bool(r->degraded == 1));
    if (r->delivery_mode) json_set(o, "delivery_mode", json_new_string(r->delivery_mode));
    if (r->code) json_set(o, "code", json_new_string(r->code));

    json_t *meta = NULL;
    if (r->meta_json && r->meta_json[0]) {
        char *err = NULL;
        json_t *m = json_parse(r->meta_json, &err);
        if (err) free(err);
        if (m && m->type == JSON_OBJECT && json_object_size(m) > 0) meta = m;
        else if (m) json_free(m);
    }
    if (!meta && (r->delivered_chars >= 0 || r->requested_chars >= 0))
        meta = json_new_object();
    if (meta) {
        if (r->delivered_chars >= 0)
            json_set(meta, "delivered_chars", json_int(r->delivered_chars));
        if (r->requested_chars >= 0)
            json_set(meta, "requested_chars", json_int(r->requested_chars));
        json_set(o, "meta", meta);
    }

    json_t *verdict = sp_classify_action(r);
    if (verdict) json_set(o, "verdict", verdict);
    return o;
}

/* PoP: cc1379_action_payload_json @ tools/computer_use tool:_action_payload */
/* The structured tool-result payload. */
char *cc1379_action_payload_json(const swarm_action_result_t *res) {
    json_t *payload = sp_action_payload(res);
    if (!payload) return NULL;
    char *out = json_serialize(payload);
    json_free(payload);
    return out;
}

/* PoP: cc1380_text_response_json @ tools/computer_use tool:_text_response */
/* The same payload rendered as the tool-result text (json.dumps default
 * separators, ASCII-escaped). */
char *cc1380_text_response_json(const swarm_action_result_t *res) {
    json_t *payload = sp_action_payload(res);
    if (!payload) return NULL;
    char *out = json_dumps_default(payload);
    json_free(payload);
    return out;
}
