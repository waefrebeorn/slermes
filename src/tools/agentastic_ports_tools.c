/*
 * agentastic_ports_tools.c — C11 ports of the tool-layer helpers listed in
 * tests/watercup/build/_ap_tools.json.
 *
 * All ports are pure where the original is pure: values in, values out.
 * The small module-global stores the originals keep (session YOLO, approval
 * grants, patch-failure counters, read-mtime tracking, filename-search
 * admission) live in static tables here. Returned char * and char ** arrays
 * are heap-owned by the caller; NULL means "absent" wherever Python returns
 * None.
 */
#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include "toolsets.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ------------------------------------------------------------------ */
/* local primitives                                                    */
/* ------------------------------------------------------------------ */

static char *ap_dup(const char *s) { return slermes_strdup(s ? s : ""); }

static char *ap_trim_dup(const char *s)
{
    if (!s) return ap_dup("");
    const char *a = s;
    const char *b = s + strlen(s);
    while (a < b && isspace((unsigned char)*a)) a++;
    while (b > a && isspace((unsigned char)*(b - 1))) b--;
    return slermes_strndup_n(a, (size_t)(b - a));
}

static void ap_trim_bounds(const char *s, size_t len, size_t *out_a, size_t *out_b)
{
    size_t a = 0, b = len;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    *out_a = a;
    *out_b = b;
}

static bool ap_strcase_eq(const char *a, const char *b)
{
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static char *ap_lower_range(const char *p, size_t n)
{
    char *out = malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)p[i];
        out[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
    }
    out[n] = '\0';
    return out;
}

static char *ap_lower_dup(const char *s) { return ap_lower_range(s, strlen(s)); }

static bool ap_in_list(const char *s, const char *const *list)
{
    for (size_t i = 0; list[i]; i++)
        if (strcmp(s, list[i]) == 0) return true;
    return false;
}

typedef struct {
    char **v;
    size_t n;
    size_t cap;
} ap_strvec;

static bool ap_strvec_push(ap_strvec *sv, char *owned)
{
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

static void ap_strvec_free(ap_strvec *sv)
{
    if (!sv->v) return;
    for (size_t i = 0; i < sv->n; i++) free(sv->v[i]);
    free(sv->v);
    sv->v = NULL;
    sv->n = 0;
    sv->cap = 0;
}

/* Serialize a scalar/string helper. */
static char *ap_json_string_out(const char *s)
{
    json_t *j = json_new_string(s ? s : "");
    if (!j) return NULL;
    char *out = json_serialize(j);
    json_free(j);
    return out;
}

static char *ap_json_bool_out(bool b)
{
    json_t *j = json_new_bool(b);
    if (!j) return NULL;
    char *out = json_serialize(j);
    json_free(j);
    return out;
}

static char *ap_json_int_out(long long v)
{
    json_t *j = json_int(v);
    if (!j) return NULL;
    char *out = json_serialize(j);
    json_free(j);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/binary_extensions.py: has_binary_extension                    */
/* ------------------------------------------------------------------ */

static const char *const AP_BINARY_EXTENSIONS[] = {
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

static const char *const AP_SQLITE_EXTENSIONS[] = { ".db", ".sqlite", ".sqlite3", NULL };

static char *ap_lower_suffix(const char *path)
{
    const char *dot = path ? strrchr(path, '.') : NULL;
    return dot ? ap_lower_dup(dot) : ap_dup("");
}

static char *ap_strip_sidecar_marker(const char *suffix)
{
    static const char *const MARKERS[] = { "-wal", "-shm", "-journal", NULL };
    if (!suffix) return NULL;
    size_t slen = strlen(suffix);
    for (size_t i = 0; MARKERS[i]; i++) {
        size_t mlen = strlen(MARKERS[i]);
        if (slen > mlen && strcmp(suffix + slen - mlen, MARKERS[i]) == 0) {
            char *base = slermes_strndup_n(suffix, slen - mlen);
            if (base && ap_in_list(base, AP_SQLITE_EXTENSIONS)) return base;
            free(base);
        }
    }
    return NULL;
}

/* PoP: wc_has_binary_extension @ tools/binary_extensions.py:has_binary_extension */
bool wc_has_binary_extension(const char *path)
{
    char *suffix = ap_lower_suffix(path);
    if (!suffix) return false;
    char *base = ap_strip_sidecar_marker(suffix);
    bool found = ap_in_list(base ? base : suffix, AP_BINARY_EXTENSIONS);
    free(base);
    free(suffix);
    return found;
}

/* ------------------------------------------------------------------ */
/* tools/clarify_tool.py: strip_recommended / mark_recommended         */
/* ------------------------------------------------------------------ */

static const char *const AP_RECOMMENDED_LABEL = "(Recommended)";

/* PoP: strip_recommended @ tools/clarify_tool.py:strip_recommended */
char *strip_recommended(const char *text)
{
    char *s = ap_trim_dup(text ? text : "");
    if (!s) return NULL;
    size_t llen = strlen(AP_RECOMMENDED_LABEL);
    size_t slen = strlen(s);
    if (slen >= llen && ap_strcase_eq(s + slen - llen, AP_RECOMMENDED_LABEL)) {
        s[slen - llen] = '\0';
        char *trimmed = ap_trim_dup(s);
        free(s);
        return trimmed;
    }
    return s;
}

/* PoP: mark_recommended @ tools/clarify_tool.py:mark_recommended */
char **mark_recommended(char **choices, size_t count)
{
    if (!choices) count = 0;
    char **out = calloc(count ? count : 1, sizeof(char *));
    if (!out) return NULL;
    if (count < 2) {
        for (size_t i = 0; i < count; i++)
            out[i] = ap_dup(choices[i]);
        return out;
    }
    char *first = ap_trim_dup(choices[0]);
    char *stripped = strip_recommended(first);
    bool already = strcmp(first, stripped) != 0;
    free(stripped);
    if (already) {
        free(first);
        for (size_t i = 0; i < count; i++)
            out[i] = ap_dup(choices[i]);
        return out;
    }
    size_t need = strlen(first) + 1 + strlen(AP_RECOMMENDED_LABEL) + 1;
    out[0] = malloc(need);
    if (out[0]) snprintf(out[0], need, "%s %s", first, AP_RECOMMENDED_LABEL);
    free(first);
    for (size_t i = 1; i < count; i++)
        out[i] = ap_dup(choices[i]);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use parse: image dimensions from raw bytes           */
/* ------------------------------------------------------------------ */

static void ap_image_dims(const unsigned char *raw, size_t len, long *out_w, long *out_h)
{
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
char *cc1672_image_dimensions_from_bytes_json(const unsigned char *raw, size_t len)
{
    long w = 0, h = 0;
    ap_image_dims(raw, len, &w, &h);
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

typedef struct {
    size_t *start;
    size_t *len;
    size_t n;
} ap_lines;

static bool ap_split_lines(const char *s, ap_lines *L)
{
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
        pos++;
    }
    return true;
}

static void ap_lines_free(ap_lines *L)
{
    free(L->start);
    free(L->len);
    L->start = L->len = NULL;
    L->n = 0;
}

static char *ap_boundary_block(const char *s, const ap_lines *L, size_t from, size_t to)
{
    if (to <= from) return ap_dup("");
    size_t total = 1;
    for (size_t i = from; i < to; i++) {
        size_t a = 0, b = L->len[i];
        if (i == from || i + 1 == to)
            ap_trim_bounds(s + L->start[i], L->len[i], &a, &b);
        total += (b - a) + 1;
    }
    char *out = malloc(total);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = from; i < to; i++) {
        size_t a = 0, b = L->len[i];
        if (i == from || i + 1 == to)
            ap_trim_bounds(s + L->start[i], L->len[i], &a, &b);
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
long *strategy_trimmed_boundary(const char *content, const char *pattern, size_t *out_n)
{
    if (out_n) *out_n = 0;
    if (!out_n) return NULL;
    if (!content) content = "";
    if (!pattern) pattern = "";

    ap_lines CL, PL;
    if (!ap_split_lines(content, &CL)) return NULL;
    if (!ap_split_lines(pattern, &PL)) { ap_lines_free(&CL); return NULL; }

    char *want = ap_boundary_block(pattern, &PL, 0, PL.n);
    if (!want) { ap_lines_free(&CL); ap_lines_free(&PL); return NULL; }

    size_t np = PL.n, clen = strlen(content);
    long *spans = NULL;
    size_t nspans = 0, cap = 0;

    for (size_t i = 0; i + np <= CL.n; i++) {
        char *block = ap_boundary_block(content, &CL, i, i + np);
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
    ap_lines_free(&CL);
    ap_lines_free(&PL);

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

static char *ap_strip_ansi_impl(const char *text)
{
    size_t n = strlen(text), w = 0;
    char *out = malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == 0x1b) {
            if (i + 1 < n && text[i + 1] == '[') {
                i += 2;
                while (i < n) {
                    unsigned char p = (unsigned char)text[i];
                    if (p >= 0x40 && p <= 0x7e) break;
                    i++;
                }
            } else if (i + 1 < n && text[i + 1] == ']') {
                i += 2;
                while (i < n) {
                    if (text[i] == '\a') break;
                    if (text[i] == 0x1b && i + 1 < n && text[i + 1] == '\\') {
                        i++;
                        break;
                    }
                    i++;
                }
            } else if (i + 1 < n) {
                i++;
            }
            continue;
        }
        if (c >= 0x80 && c <= 0x9f) {
            if (c == 0x9b) {
                i++;
                while (i < n) {
                    unsigned char p = (unsigned char)text[i];
                    if (p >= 0x40 && p <= 0x7e) break;
                    i++;
                }
            }
            continue;
        }
        out[w++] = text[i];
    }
    out[w] = '\0';
    return out;
}

/* PoP: wc_strip_ansi @ tools/ansi_strip.py:strip_ansi */
char *wc_strip_ansi(const char *text)
{
    if (!text) return ap_dup("");
    bool candidate = false;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        if (*p == 0x1b || (*p >= 0x80 && *p <= 0x9f)) { candidate = true; break; }
    }
    if (!candidate) return ap_dup(text);
    char *clean = ap_strip_ansi_impl(text);
    return clean ? clean : ap_dup(text);
}

/* ------------------------------------------------------------------ */
/* tools/memory_tool_store.py: _parse_entries                          */
/* ------------------------------------------------------------------ */

/* PoP: parse_entries @ tools/memory_tool_store.py:_parse_entries */
char **parse_entries(const char *raw, size_t *out_n)
{
    static const char DELIM[] = "\n\xc2\xa7\n";
    if (out_n) *out_n = 0;
    if (!out_n) return NULL;
    if (!raw) raw = "";

    const size_t dlen = sizeof(DELIM) - 1;
    ap_strvec out = { 0 };
    const char *p = raw;

    for (;;) {
        const char *hit = strstr(p, DELIM);
        size_t piece = hit ? (size_t)(hit - p) : strlen(p);
        char *slice = slermes_strndup_n(p, piece);
        char *clean = slice ? ap_trim_dup(slice) : NULL;
        free(slice);
        if (!clean) break;
        if (clean[0]) {
            if (!ap_strvec_push(&out, clean)) { free(clean); break; }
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
char *cc787_validate_toolset_json(const char *name)
{
    const char *n = name ? name : "";
    bool valid = strcmp(n, "all") == 0 || strcmp(n, "*") == 0;

    if (!valid && n[0]) valid = toolsets_get_static(n) != NULL;

    if (!valid && n[0]) {
        size_t cnt = 0;
        char **names = toolsets_get_names(&cnt);
        for (size_t i = 0; i < cnt && !valid; i++)
            if (strcmp(names[i], n) == 0) valid = true;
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

static void ap_str_of(const json_t *v, char *buf, size_t cap)
{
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
char *cc1788_doctor_json(const char *doctor_stdout)
{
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
            static const char *const FIELDS[] = { "label", "status", "message", NULL };
            for (size_t f = 0; FIELDS[f]; f++) {
                ap_str_of(json_obj_get(p, FIELDS[f]), buf, sizeof buf);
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

static ap_strvec AP_SESSION_YOLO = { 0 };

typedef struct {
    char *session;
    char *key;
} ap_grant;

static ap_grant *AP_SESSION_GRANTS = NULL;
static size_t AP_SESSION_GRANT_N = 0;
static size_t AP_SESSION_GRANT_CAP = 0;

static ap_strvec AP_PERMANENT_GRANTS = { 0 };

static bool ap_has_session_grant(const char *session_key, const char *key)
{
    for (size_t i = 0; i < AP_SESSION_GRANT_N; i++)
        if (strcmp(AP_SESSION_GRANTS[i].session, session_key) == 0 &&
            strcmp(AP_SESSION_GRANTS[i].key, key) == 0)
            return true;
    return false;
}

static bool ap_has_permanent_grant(const char *key)
{
    for (size_t i = 0; i < AP_PERMANENT_GRANTS.n; i++)
        if (strcmp(AP_PERMANENT_GRANTS.v[i], key) == 0) return true;
    return false;
}

static const char *ap_approval_scope(const char *session_key, const char *pattern_key)
{
    if (!pattern_key) return NULL;
    if (ap_has_permanent_grant(pattern_key)) return "permanent";
    if (session_key && session_key[0] && ap_has_session_grant(session_key, pattern_key))
        return "session";
    return NULL;
}

/* PoP: wc_yolo @ tools/approval.py:is_session_yolo_enabled */
bool wc_yolo(const char *session_key)
{
    if (!session_key || !session_key[0]) return false;
    for (size_t i = 0; i < AP_SESSION_YOLO.n; i++)
        if (strcmp(AP_SESSION_YOLO.v[i], session_key) == 0) return true;
    return false;
}

/* PoP: cc1320_is_approved_json @ tools/approval.py:is_approved */
char *cc1320_is_approved_json(const char *session_key, const char *pattern_key)
{
    const char *scope = ap_approval_scope(session_key, pattern_key);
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

static const char *const AP_MODIFIER_NAMES[] = {
    "cmd", "command", "shift", "option", "alt", "ctrl", "control", "fn", NULL
};

static const char *ap_key_alias_of(const char *part)
{
    if (strcmp(part, "command") == 0) return "cmd";
    if (strcmp(part, "alt") == 0) return "option";
    if (strcmp(part, "control") == 0) return "ctrl";
    return part;
}

static bool ap_is_combo_sep(char c) { return c == '+' || c == '-'; }

/* PoP: _parse_key_combo @ tools/computer_use parse:_parse_key_combo */
char *_parse_key_combo(const char *keys, char ***out_modifiers, size_t *out_nmods)
{
    if (out_modifiers) *out_modifiers = NULL;
    if (out_nmods) *out_nmods = 0;
    if (!keys) return NULL;

    ap_strvec mods = { 0 };
    char *key = NULL;
    size_t i = 0, len = strlen(keys);

    for (;;) {
        size_t start = i;
        while (i < len && !ap_is_combo_sep(keys[i])) i++;
        size_t end = i;
        if (i < len) i++;

        size_t a = start, b = end;
        while (a < b && isspace((unsigned char)keys[a])) a++;
        while (b > a && isspace((unsigned char)keys[b - 1])) b--;

        if (b > a) {
            char *part = ap_lower_range(keys + a, b - a);
            if (!part) break;
            const char *normalized = ap_key_alias_of(part);
            if (ap_in_list(normalized, AP_MODIFIER_NAMES)) {
                char *copy = ap_dup(normalized);
                if (!copy || !ap_strvec_push(&mods, copy)) { free(copy); free(part); break; }
            } else {
                free(key);
                key = ap_dup(part);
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
            free(mods.v);
        } else {
            ap_strvec_free(&mods);
            nmods = 0;
        }
    }
    if (out_modifiers) {
        *out_modifiers = arr;
        if (out_nmods) *out_nmods = nmods;
    } else {
        for (size_t k = 0; k < nmods; k++) free(arr[k]);
        free(arr);
        if (out_nmods) *out_nmods = 0;
    }
    return key;
}

/* ------------------------------------------------------------------ */
/* tools/computer_use: action-result envelope                          */
/* ------------------------------------------------------------------ */

typedef struct {
    bool present;
    const char *recommended;
    const char *reason;
} ap_escalation;

typedef struct {
    bool ok;
    const char *action;
    const char *message;
    int verified;         /* -1 None, 0 False, 1 True */
    const char *effect;
    const char *path;
    int degraded;         /* -1 None */
    const char *delivery_mode;
    const char *code;
    ap_escalation escalation;
    const char *meta_json;
    int delivered_chars;
    int requested_chars;
} swarm_action_result_t;

static const char *const AP_HINT_UNVERIFIABLE =
    "Input was delivered but not confirmed. Re-capture and check the result "
    "BEFORE any retry \xe2\x80\x94 do not repeat the input on an escalation "
    "recommendation alone.";

static const char *const AP_HINT_CLIMB =
    "The input likely did not land. Climb one rung following `recommended`: "
    "'px' \xe2\x86\x92 re-issue by coordinate; 'foreground' (or a failed pixel "
    "click) \xe2\x86\x92 re-issue with delivery_mode='foreground' (separate "
    "approval). Do not predict the rung from the app being Electron/Chromium "
    "\xe2\x80\x94 react to this signal.";

static const char *const AP_HINT_SET_VALUE =
    "0 characters landed: this input drops synthetic keystrokes, so no delivery "
    "rung will fix it. Climb to the set_value action on the field's element "
    "index instead \xe2\x80\x94 it is an action, not a delivery mode, and sets "
    "the value through the accessibility API, bypassing event filtering. "
    "Re-capture first if the index is stale.";

static const char *const AP_HINT_TRANSPORT =
    "Transport succeeded but the effect is unproven. Re-capture and confirm "
    "before continuing.";

static json_t *ap_classify_action(const swarm_action_result_t *r)
{
    json_t *v = json_new_object();
    if (!v) return NULL;

    if ((r->effect && strcmp(r->effect, "confirmed") == 0) || r->verified == 1) {
        json_set(v, "decision", json_new_string("done"));
        return v;
    }
    if (r->effect && strcmp(r->effect, "unverifiable") == 0) {
        json_set(v, "decision", json_new_string("verify_fresh_state"));
        json_set(v, "hint", json_new_string(AP_HINT_UNVERIFIABLE));
        return v;
    }
    bool suspected = r->effect && strcmp(r->effect, "suspected_noop") == 0;
    if (suspected || !r->ok || r->code != NULL) {
        bool typing = (r->action && strcmp(r->action, "type") == 0) ||
                      (r->action && strcmp(r->action, "type_text") == 0);
        if (typing && r->code && strcmp(r->code, "type_text_incomplete") == 0 &&
            r->delivered_chars >= 0 && r->requested_chars >= 0 &&
            r->requested_chars > 0 && r->delivered_chars <= 0) {
            json_set(v, "decision", json_new_string("escalate"));
            json_set(v, "recommended", json_new_string("set_value"));
            json_set(v, "hint", json_new_string(AP_HINT_SET_VALUE));
            return v;
        }
        json_set(v, "decision", json_new_string("escalate"));
        if (r->escalation.present && r->escalation.recommended)
            json_set(v, "recommended", json_new_string(r->escalation.recommended));
        json_set(v, "hint", json_new_string(AP_HINT_CLIMB));
        return v;
    }
    json_set(v, "decision", json_new_string("verify_fresh_state"));
    json_set(v, "hint", json_new_string(AP_HINT_TRANSPORT));
    return v;
}

static json_t *ap_action_payload(const swarm_action_result_t *r)
{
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

    json_t *verdict = ap_classify_action(r);
    if (verdict) json_set(o, "verdict", verdict);
    return o;
}

/* PoP: cc1379_action_payload_json @ tools/computer_use tool:_action_payload */
char *cc1379_action_payload_json(const swarm_action_result_t *res)
{
    json_t *payload = ap_action_payload(res);
    if (!payload) return NULL;
    char *out = json_serialize(payload);
    json_free(payload);
    return out;
}

/* PoP: cc1380_text_response_json @ tools/computer_use tool:_text_response */
char *cc1380_text_response_json(const swarm_action_result_t *res)
{
    json_t *payload = ap_action_payload(res);
    if (!payload) return NULL;
    char *out = json_dumps_default(payload);
    json_free(payload);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/discord_tool.py: token / requirements / cache reset           */
/* ------------------------------------------------------------------ */

static char *ap_env_trimmed(const char *name)
{
    const char *v = getenv(name);
    if (!v) return NULL;
    char *t = ap_trim_dup(v);
    if (!t || !t[0]) { free(t); return NULL; }
    return t;
}

/* PoP: cc1544_get_bot_token_json @ tools/discord_tool.py:_get_bot_token */
char *cc1544_get_bot_token_json(void)
{
    char *tok = ap_env_trimmed("DISCORD_BOT_TOKEN");
    if (!tok) return ap_dup("null");
    char *out = ap_json_string_out(tok);
    free(tok);
    return out;
}

/* PoP: cc1544_check_discord_tool_requirements_json @ tools/discord_tool.py:check_discord_tool_requirements */
char *cc1544_check_discord_tool_requirements_json(void)
{
    char *tok = ap_env_trimmed("DISCORD_BOT_TOKEN");
    bool have = tok != NULL;
    free(tok);
    return ap_json_bool_out(have);
}

/* PoP: cc1544_reset_capability_cache_json @ tools/discord_tool.py:_reset_capability_cache */
char *cc1544_reset_capability_cache_json(void)
{
    return ap_dup("null");
}

/* ------------------------------------------------------------------ */
/* tools/file_operations.py: binary file description                   */
/* ------------------------------------------------------------------ */

static const struct {
    const unsigned char *prefix;
    size_t len;
    const char *name;
} AP_MAGIC_SIGNATURES[] = {
    { (const unsigned char *)"\x89PNG\r\n\x1a\n", 8, "PNG image data" },
    { (const unsigned char *)"\xff\xd8\xff", 3, "JPEG image data" },
    { (const unsigned char *)"GIF87a", 6, "GIF image data" },
    { (const unsigned char *)"GIF89a", 6, "GIF image data" },
    { (const unsigned char *)"RIFF", 4, "RIFF container (WAV/AVI/WebP family)" },
    { (const unsigned char *)"%PDF-", 5, "PDF document" },
    { (const unsigned char *)"PK\x03\x04", 4, "ZIP archive (also docx/xlsx/jar/apk)" },
    { (const unsigned char *)"PK\x05\x06", 4, "ZIP archive (empty)" },
    { (const unsigned char *)"\x1f\x8b", 2, "gzip compressed data" },
    { (const unsigned char *)"BZh", 3, "bzip2 compressed data" },
    { (const unsigned char *)"\xfd" "7zXZ\x00", 6, "xz compressed data" },
    { (const unsigned char *)"7z\xbc\xaf\x27\x1c", 6, "7-Zip archive" },
    { (const unsigned char *)"\x7f" "ELF", 4, "ELF executable" },
    { (const unsigned char *)"MZ", 2, "Windows PE executable" },
    { (const unsigned char *)"\xcf\xfa\xed\xfe", 4, "Mach-O executable (64-bit)" },
    { (const unsigned char *)"\xca\xfe\xba\xbe", 4, "Mach-O universal binary / Java class" },
    { (const unsigned char *)"SQLite format 3\x00", 16, "SQLite database" },
    { (const unsigned char *)"OggS", 4, "Ogg container" },
    { (const unsigned char *)"fLaC", 4, "FLAC audio" },
    { (const unsigned char *)"ID3", 3, "MP3 audio (ID3 tag)" },
    { (const unsigned char *)"\x00\x00\x00", 3, "ISO media container (MP4/MOV family)" },
    { (const unsigned char *)"BM", 2, "BMP image data" },
    { (const unsigned char *)"II*\x00", 4, "TIFF image data (little-endian)" },
    { (const unsigned char *)"MM\x00*", 4, "TIFF image data (big-endian)" },
};

static const char *ap_identify_binary_kind(const unsigned char *sample, size_t len)
{
    if (!sample || len == 0) return "unknown binary";
    size_t n = sizeof(AP_MAGIC_SIGNATURES) / sizeof(AP_MAGIC_SIGNATURES[0]);
    for (size_t i = 0; i < n; i++) {
        if (len < AP_MAGIC_SIGNATURES[i].len) continue;
        if (memcmp(sample, AP_MAGIC_SIGNATURES[i].prefix, AP_MAGIC_SIGNATURES[i].len) != 0)
            continue;
        if (strncmp(AP_MAGIC_SIGNATURES[i].name, "ISO media", 9) == 0) {
            if (len < 8 || memcmp(sample + 4, "ftyp", 4) != 0) continue;
        }
        return AP_MAGIC_SIGNATURES[i].name;
    }
    return "unknown binary";
}

/* PoP: cc1289_identify_binary_bytes_json @ tools/file_operations.py:identify_binary_bytes */
char *cc1289_identify_binary_bytes_json(const unsigned char *sample, size_t len)
{
    return ap_json_string_out(ap_identify_binary_kind(sample, len));
}

/* PoP: cc1289_describe_binary_file_json @ tools/file_operations.py:describe_binary_file */
char *cc1289_describe_binary_file_json(const unsigned char *sample, size_t len,
                                       long long file_size)
{
    const char *kind = ap_identify_binary_kind(sample, len);
    char szbuf[64];
    if (file_size >= 1024LL * 1024) {
        snprintf(szbuf, sizeof szbuf, "%.1f MB", (double)file_size / (1024.0 * 1024.0));
    } else if (file_size >= 1024) {
        snprintf(szbuf, sizeof szbuf, "%.1f KB", (double)file_size / 1024.0);
    } else {
        snprintf(szbuf, sizeof szbuf, "%lld bytes", file_size);
    }
    size_t need = strlen(kind) + strlen(szbuf) + 64;
    char *desc = malloc(need);
    if (!desc) return NULL;
    snprintf(desc, need, "Binary file (%s, %s) \xe2\x80\x94 cannot display as text.",
             kind, szbuf);
    char *out = ap_json_string_out(desc);
    free(desc);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/file_operations_search.py: filename-search admission          */
/* ------------------------------------------------------------------ */

static ap_strvec AP_ACTIVE_FILENAME_ROOTS = { 0 };

static bool ap_root_active(const char *key)
{
    for (size_t i = 0; i < AP_ACTIVE_FILENAME_ROOTS.n; i++)
        if (strcmp(AP_ACTIVE_FILENAME_ROOTS.v[i], key) == 0) return true;
    return false;
}

/* PoP: _acquire_filename_search_roots @ tools/file_operations_search.py:_acquire_filename_search_roots */
bool _acquire_filename_search_roots(const char *const *keys, size_t n_keys)
{
    if (!keys || n_keys == 0) return true;
    for (size_t i = 0; i < n_keys; i++) {
        if (!keys[i]) continue;
        if (ap_root_active(keys[i])) return false;
    }
    for (size_t i = 0; i < n_keys; i++) {
        if (!keys[i]) continue;
        char *copy = ap_dup(keys[i]);
        if (!copy || !ap_strvec_push(&AP_ACTIVE_FILENAME_ROOTS, copy)) free(copy);
    }
    return true;
}

/* PoP: _release_filename_search_roots @ tools/file_operations_search.py:_release_filename_search_roots */
void _release_filename_search_roots(const char *const *keys, size_t n_keys)
{
    if (!keys) return;
    for (size_t k = 0; k < n_keys; k++) {
        if (!keys[k]) continue;
        for (size_t i = 0; i < AP_ACTIVE_FILENAME_ROOTS.n; ) {
            if (strcmp(AP_ACTIVE_FILENAME_ROOTS.v[i], keys[k]) == 0) {
                free(AP_ACTIVE_FILENAME_ROOTS.v[i]);
                memmove(&AP_ACTIVE_FILENAME_ROOTS.v[i],
                        &AP_ACTIVE_FILENAME_ROOTS.v[i + 1],
                        (AP_ACTIVE_FILENAME_ROOTS.n - i) * sizeof(char *));
                AP_ACTIVE_FILENAME_ROOTS.n--;
            } else {
                i++;
            }
        }
    }
}

/* Lexical normalization: join relative roots against fallback_cwd, collapse
 * duplicate slashes, resolve '.' and '..'. */
static char *ap_normalize_root(const char *root, const char *fallback_cwd)
{
    char joined[4096];
    if (!root) root = "";
    if (root[0] == '/' || !fallback_cwd || !fallback_cwd[0])
        snprintf(joined, sizeof joined, "%s", root);
    else
        snprintf(joined, sizeof joined, "%s/%s", fallback_cwd, root);

    char tmp[4096];
    char *parts[512];
    int cnt = 0;
    int abs = joined[0] == '/';
    const char *p = joined;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *s = p;
        while (*p && *p != '/') p++;
        size_t len = (size_t)(p - s);
        if (len == 1 && s[0] == '.') continue;
        if (len == 2 && s[0] == '.' && s[1] == '.') {
            if (cnt > 0) {
                free(parts[--cnt]);
            } else if (!abs) {
                parts[cnt] = malloc(3);
                if (parts[cnt]) { snprintf(parts[cnt], 3, ".."); cnt++; }
            }
            continue;
        }
        parts[cnt] = malloc(len + 1);
        if (!parts[cnt]) break;
        memcpy(parts[cnt], s, len);
        parts[cnt][len] = '\0';
        cnt++;
        if (cnt >= 512) break;
    }

    size_t pos = 0;
    if (abs) tmp[pos++] = '/';
    for (int k = 0; k < cnt; k++) {
        if (k) tmp[pos++] = '/';
        size_t plen = strlen(parts[k]);
        if (pos + plen < sizeof(tmp) - 1) {
            memcpy(tmp + pos, parts[k], plen);
            pos += plen;
        }
        free(parts[k]);
    }
    if (pos == 0) tmp[pos++] = '/';
    tmp[pos] = '\0';
    return ap_dup(tmp);
}

/* PoP: _filename_search_root_keys @ tools/file_operations_search.py:_filename_search_root_keys */
char *_filename_search_root_keys(const char *env_module, const char *env_qualname,
                                 const char *const *roots, size_t n_roots,
                                 const char *fallback_cwd)
{
    if (!env_module) env_module = "";
    if (!env_qualname) env_qualname = "";
    json_t *arr = json_new_array();
    if (!arr) return NULL;

    ap_strvec seen = { 0 };
    for (size_t i = 0; i < n_roots; i++) {
        char *norm = ap_normalize_root(roots ? roots[i] : "", fallback_cwd);
        if (!norm) continue;
        size_t need = strlen(env_module) + strlen(env_qualname) + strlen(norm) + 3;
        char *flat = malloc(need);
        if (!flat) { free(norm); continue; }
        snprintf(flat, need, "%s\x1f%s\x1f%s", env_module, env_qualname, norm);
        free(norm);

        bool dup = false;
        for (size_t k = 0; k < seen.n; k++)
            if (strcmp(seen.v[k], flat) == 0) { dup = true; break; }
        if (dup) { free(flat); continue; }
        if (!ap_strvec_push(&seen, flat)) { free(flat); continue; }

        /* Split the flat key back into the triple. */
        char *p1 = strchr(flat, '\x1f');
        char *p2 = p1 ? strchr(p1 + 1, '\x1f') : NULL;
        if (!p1 || !p2) continue;
        *p1 = '\0';
        *p2 = '\0';
        json_t *triple = json_new_array();
        if (triple) {
            json_append(triple, json_new_string(flat));
            json_append(triple, json_new_string(p1 + 1));
            json_append(triple, json_new_string(p2 + 1));
            json_append(arr, triple);
        }
        *p1 = '\x1f';
        *p2 = '\x1f';
    }
    ap_strvec_free(&seen);

    char *out = json_serialize(arr);
    json_free(arr);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/file_operations.py: image redirect result                     */
/* ------------------------------------------------------------------ */

/* PoP: cc1286_image_redirect_result_json @ tools/file_operations.py:_image_redirect_result */
char *cc1286_image_redirect_result_json(long long file_size)
{
    json_t *o = json_new_object();
    if (!o) return NULL;
    json_set(o, "is_image", json_new_bool(true));
    json_set(o, "is_binary", json_new_bool(true));
    json_set(o, "file_size", json_int(file_size));
    json_set(o, "hint", json_new_string(
        "Image file detected. Automatically redirected to vision_analyze tool. "
        "Use vision_analyze with this file path to inspect the image contents."));
    char *out = json_serialize(o);
    json_free(o);
    return out;
}

/* ------------------------------------------------------------------ */
/* tools/file_tools_read_tracking.py: staleness and patch failures     */
/* ------------------------------------------------------------------ */

typedef struct {
    char *task_id;
    char *path;
    long long mtime;
} ap_read_mtime;

static ap_read_mtime *AP_READ_MTIMES = NULL;
static size_t AP_READ_MTIME_N = 0;
static size_t AP_READ_MTIME_CAP = 0;

static ap_read_mtime *ap_mtime_lookup(const char *task_id, const char *path)
{
    for (size_t i = 0; i < AP_READ_MTIME_N; i++)
        if (strcmp(AP_READ_MTIMES[i].task_id, task_id) == 0 &&
            strcmp(AP_READ_MTIMES[i].path, path) == 0)
            return &AP_READ_MTIMES[i];
    return NULL;
}

static ap_read_mtime *ap_mtime_record(const char *task_id, const char *path, long long mtime)
{
    if (AP_READ_MTIME_N + 1 > AP_READ_MTIME_CAP) {
        size_t cap = AP_READ_MTIME_CAP ? AP_READ_MTIME_CAP * 2 : 16;
        ap_read_mtime *nt = realloc(AP_READ_MTIMES, cap * sizeof(ap_read_mtime));
        if (!nt) return NULL;
        AP_READ_MTIMES = nt;
        AP_READ_MTIME_CAP = cap;
    }
    char *t = ap_dup(task_id);
    char *p = ap_dup(path);
    if (!t || !p) { free(t); free(p); return NULL; }
    ap_read_mtime *slot = &AP_READ_MTIMES[AP_READ_MTIME_N++];
    slot->task_id = t;
    slot->path = p;
    slot->mtime = mtime;
    return slot;
}

/* PoP: cc1361_check_file_staleness_json @ tools/file_tools_read_tracking.py:_check_file_staleness */
char *cc1361_check_file_staleness_json(const char *filepath, const char *task_id)
{
    if (!filepath) return ap_dup("null");
    if (!task_id) task_id = "default";
    struct stat st;
    if (stat(filepath, &st) != 0) return ap_dup("null");
    long long mtime = (long long)st.st_mtime;
    ap_read_mtime *rec = ap_mtime_lookup(task_id, filepath);
    if (!rec) {
        ap_mtime_record(task_id, filepath, mtime);
        return ap_dup("null");
    }
    if (rec->mtime == mtime) return ap_dup("null");
    rec->mtime = mtime;
    size_t need = strlen(filepath) + 320;
    char *warn = malloc(need);
    if (!warn) return NULL;
    snprintf(warn, need,
        "Warning: %s was modified since you last read it "
        "(external edit or concurrent agent). The content you read may be "
        "stale. Consider re-reading the file to verify before writing.",
        filepath);
    char *out = ap_json_string_out(warn);
    free(warn);
    return out;
}

/* Static consecutive-failure tracker: task -> path -> count (cap 64). */
typedef struct {
    char *path;
    int count;
} ap_patch_entry;

typedef struct {
    char *task_id;
    ap_patch_entry *entries;
    size_t n;
    size_t cap;
} ap_patch_task;

static ap_patch_task *AP_PATCH_TASKS = NULL;
static size_t AP_PATCH_TASK_N = 0;
static size_t AP_PATCH_TASK_CAP = 0;
#define AP_PATCH_FAILURE_PATHS_CAP 64

static ap_patch_task *ap_patch_task_get(const char *task_id, bool create)
{
    for (size_t i = 0; i < AP_PATCH_TASK_N; i++)
        if (strcmp(AP_PATCH_TASKS[i].task_id, task_id) == 0)
            return &AP_PATCH_TASKS[i];
    if (!create) return NULL;
    if (AP_PATCH_TASK_N + 1 > AP_PATCH_TASK_CAP) {
        size_t cap = AP_PATCH_TASK_CAP ? AP_PATCH_TASK_CAP * 2 : 8;
        ap_patch_task *nt = realloc(AP_PATCH_TASKS, cap * sizeof(ap_patch_task));
        if (!nt) return NULL;
        AP_PATCH_TASKS = nt;
        AP_PATCH_TASK_CAP = cap;
    }
    ap_patch_task *t = &AP_PATCH_TASKS[AP_PATCH_TASK_N++];
    memset(t, 0, sizeof *t);
    t->task_id = ap_dup(task_id);
    return t;
}

/* PoP: cc1362_record_patch_failure_json @ tools/file_tools_read_tracking.py:_record_patch_failure */
char *cc1362_record_patch_failure_json(const char *task_id, const char *resolved_path)
{
    if (!task_id) task_id = "default";
    if (!resolved_path) resolved_path = "";
    ap_patch_task *task = ap_patch_task_get(task_id, true);
    if (!task) return ap_json_int_out(0);

    for (size_t i = 0; i < task->n; i++) {
        if (strcmp(task->entries[i].path, resolved_path) == 0) {
            task->entries[i].count++;
            return ap_json_int_out(task->entries[i].count);
        }
    }
    if (task->n >= AP_PATCH_FAILURE_PATHS_CAP) {
        /* Evict the oldest entry. */
        free(task->entries[0].path);
        memmove(&task->entries[0], &task->entries[1],
                (task->n - 1) * sizeof(ap_patch_entry));
        task->n--;
    }
    if (task->n + 1 > task->cap) {
        size_t cap = task->cap ? task->cap * 2 : 8;
        ap_patch_entry *ne = realloc(task->entries, cap * sizeof(ap_patch_entry));
        if (!ne) return ap_json_int_out(0);
        task->entries = ne;
        task->cap = cap;
    }
    task->entries[task->n].path = ap_dup(resolved_path);
    task->entries[task->n].count = 1;
    task->n++;
    return ap_json_int_out(1);
}

/* PoP: cc1362_reset_patch_failures_json @ tools/file_tools_read_tracking.py:_reset_patch_failures */
char *cc1362_reset_patch_failures_json(const char *task_id, const char *const *resolved_paths,
                                       size_t n_paths)
{
    if (!task_id) task_id = "default";
    if (!resolved_paths || n_paths == 0) return ap_dup("null");
    ap_patch_task *task = ap_patch_task_get(task_id, false);
    if (!task) return ap_dup("null");
    for (size_t k = 0; k < n_paths; k++) {
        if (!resolved_paths[k]) continue;
        for (size_t i = 0; i < task->n; ) {
            if (strcmp(task->entries[i].path, resolved_paths[k]) == 0) {
                free(task->entries[i].path);
                memmove(&task->entries[i], &task->entries[i + 1],
                        (task->n - i - 1) * sizeof(ap_patch_entry));
                task->n--;
            } else {
                i++;
            }
        }
    }
    return ap_dup("null");
}

/* ------------------------------------------------------------------ */
/* tools/file_tools.py: read-blocked search results                    */
/* ------------------------------------------------------------------ */

static bool ap_path_segment_blocked(const char *seg)
{
    static const char *const BLOCKED[] = {
        ".ssh", ".gnupg", ".aws", ".kube", ".docker", ".cache", "__pycache__",
        "node_modules", "credentials", "secrets", NULL
    };
    for (size_t i = 0; BLOCKED[i]; i++)
        if (ap_strcase_eq(seg, BLOCKED[i])) return true;
    if (strncmp(seg, ".env", 4) == 0) return true;
    return false;
}

static bool ap_path_is_read_blocked(const char *path)
{
    if (!path || !path[0]) return false;
    const char *p = path;
    while (*p) {
        while (*p == '/' || *p == '\\') p++;
        const char *s = p;
        while (*p && *p != '/' && *p != '\\') p++;
        size_t len = (size_t)(p - s);
        if (len == 0) break;
        char *seg = slermes_strndup_n(s, len);
        if (!seg) continue;
        bool hit = ap_path_segment_blocked(seg);
        free(seg);
        if (hit) return true;
    }
    return false;
}

static const char *ap_item_path(const json_t *item)
{
    if (!item || item->type != JSON_OBJECT) return NULL;
    static const char *const KEYS[] = { "path", "file", "filepath", NULL };
    for (size_t i = 0; KEYS[i]; i++) {
        json_t *v = json_obj_get(item, KEYS[i]);
        if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    }
    return NULL;
}

static size_t ap_filter_array(json_t *arr)
{
    if (!arr || arr->type != JSON_ARRAY) return 0;
    size_t w = 0, omitted = 0;
    for (size_t r = 0; r < arr->c.count; r++) {
        json_t *item = arr->c.items[r];
        if (ap_path_is_read_blocked(ap_item_path(item))) {
            json_free(item);
            omitted++;
        } else {
            arr->c.items[w++] = item;
        }
    }
    arr->c.count = w;
    return omitted;
}

/* PoP: cc1361_filter_read_blocked_search_results_json @ tools/file_tools.py:_filter_read_blocked_search_results */
char *cc1361_filter_read_blocked_search_results_json(json_t *result, const char *task_id)
{
    (void)task_id;
    size_t omitted = 0;
    if (!result) return ap_json_int_out(0);
    if (result->type == JSON_ARRAY) {
        omitted = ap_filter_array(result);
    } else if (result->type == JSON_OBJECT) {
        static const char *const KEYS[] = { "files", "results", NULL };
        for (size_t i = 0; KEYS[i]; i++) {
            json_t *v = json_obj_get(result, KEYS[i]);
            if (v && v->type == JSON_ARRAY) omitted += ap_filter_array(v);
        }
    }
    return ap_json_int_out((long long)omitted);
}

/* ------------------------------------------------------------------ */
/* tools/file_tools_write_guards.py: path and content guards           */
/* ------------------------------------------------------------------ */

/* PoP: file_tools_get_slermes_config_resolved @ tools/file_tools_write_guards.py:_get_slermes_config_resolved */
char *file_tools_get_slermes_config_resolved(void)
{
    const char *home = getenv("HOME");
    if (!home || !home[0]) return NULL;
    size_t need = strlen(home) + strlen("/.slermes/config.yaml") + 1;
    char *out = malloc(need);
    if (!out) return NULL;
    snprintf(out, need, "%s/.slermes/config.yaml", home);
    return out;
}

static bool ap_is_internal_status_text(const char *content)
{
    static const char *const STATUS =
        "File unchanged since last read. The content from the earlier "
        "read_file result in this conversation is still current \xe2\x80\x94 "
        "refer to that instead of re-reading.";
    if (!content) return false;
    char *s = ap_trim_dup(content);
    if (!s) return false;
    bool hit = strcmp(s, STATUS) == 0 ||
               (strstr(s, STATUS) != NULL && strlen(s) <= 2 * strlen(STATUS));
    free(s);
    return hit;
}

static bool ap_looks_numbered(const char *content)
{
    if (!content) return false;
    size_t total = 0, numbered = 0;
    const char *p = content;
    while (*p) {
        const char *end = p;
        while (*end && *end != '\n') end++;
        size_t a = 0, b = (size_t)(end - p);
        ap_trim_bounds(p, b, &a, &b);
        if (b > a) {
            total++;
            size_t c = a;
            while (c < b && isdigit((unsigned char)p[c])) c++;
            if (c > a && c < b && p[c] == '|') numbered++;
        }
        if (*end) p = end + 1;
        else break;
    }
    if (total < 2 || numbered < 2) return false;
    return (double)numbered / (double)total >= 0.6;
}

/* PoP: cc1362_is_internal_file_tool_content_json @ tools/file_tools_write_guards.py:_is_internal_file_tool_content */
char *cc1362_is_internal_file_tool_content_json(const char *content)
{
    bool internal = ap_is_internal_status_text(content) || ap_looks_numbered(content);
    return ap_json_bool_out(internal);
}

/* ------------------------------------------------------------------ */
/* tools/fuzzy_match.py: _backslash_runs                                */
/* ------------------------------------------------------------------ */

/* PoP: _backslash_runs @ tools/fuzzy_match.py:_backslash_runs */
long *_backslash_runs(const char *s, size_t *out_n)
{
    if (out_n) *out_n = 0;
    if (!s) return NULL;
    long *runs = NULL;
    size_t n = 0, cap = 0;
    size_t i = 0, L = strlen(s);
    while (i < L) {
        if (s[i] == '\\') {
            size_t j = i;
            while (j < L && s[j] == '\\') j++;
            if (n + 1 > cap) {
                size_t ncap = cap ? cap * 2 : 8;
                long *nr = realloc(runs, ncap * sizeof(long));
                if (!nr) { free(runs); return NULL; }
                runs = nr;
                cap = ncap;
            }
            runs[n++] = (long)(j - i);
            i = j;
        } else {
            i++;
        }
    }
    if (out_n) *out_n = n;
    return runs;
}
