#define _GNU_SOURCE
#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include <stdio.h>
/*
 * verification_stop.c - C home for upstream Slermes agent/verification_stop.py.
 *
 * PoP: w9_verification_1c81c6_is_non_code_path @ agent/verification_stop.py:_is_non_code_path
 * PoP: w9_verification_1c81c6_format_changed_paths @ agent/verification_stop.py:_format_changed_paths
 * PoP: w9_verification_1c81c6_verify_on_stop_enabled_ex @ agent/verification_stop.py:verify_on_stop_enabled
 *
 * The env lookup is an explicit seam: Windows CRT setenv(name,"") UNSETS the
 * variable while Python os.environ[name]="" keeps it, so the caller injects the
 * resolved SLERMES_VERIFY_ON_STOP value instead of mutating the process env.
 */
#include "noc_w9_verification_1c81c6.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const VS_EXTENSIONS[] = {
    ".md", ".markdown", ".mdx", ".rst", ".txt", ".text", ".adoc", ".asciidoc", ".org", ".log", ".csv", ".tsv"
};
static const char *const VS_FILENAMES[] = {
    "license", "licence", "notice", "authors", "contributors", "changelog", "codeowners"
};
static const int VS_MAX_PATHS = 8;

static char *vs_lower_dup(const char *s) {
    char *out = _strdup(s ? s : "");
    for (char *p = out; *p; ++p) *p = (char)tolower((unsigned char)*p);
    return out;
}

static char *vs_strip_lower(const char *s) {
    while (s && isspace((unsigned char)*s)) s++;
    size_t n = s ? strlen(s) : 0;
    while (n && isspace((unsigned char)s[n - 1])) n--;
    char *out = (char *)malloc(n + 1);
    for (size_t i = 0; i < n; ++i) out[i] = (char)tolower((unsigned char)s[i]);
    out[n] = '\0';
    return out;
}

static int vs_in(const char *needle, const char *const *table, size_t n) {
    for (size_t i = 0; i < n; ++i) if (!strcmp(needle, table[i])) return 1;
    return 0;
}

int w9_verification_1c81c6_is_non_code_path(const char *raw) {
    if (!raw) return 0;
    const char *base = raw;
    for (const char *p = raw; *p; ++p) if (*p == '/' || *p == '\\') base = p + 1;
    const char *dot = NULL;
    for (const char *p = base; *p; ++p) if (*p == '.') dot = p;
    char *low = vs_lower_dup(base);
    int answer;
    if (dot && dot > base) {
        char *suffix = vs_lower_dup(dot);
        answer = vs_in(suffix, VS_EXTENSIONS, sizeof(VS_EXTENSIONS) / sizeof(VS_EXTENSIONS[0]));
        free(suffix);
    } else {
        answer = vs_in(low, VS_FILENAMES, sizeof(VS_FILENAMES) / sizeof(VS_FILENAMES[0]));
    }
    free(low);
    return answer;
}

json_t *w9_verification_1c81c6_format_changed_paths(json_t *paths) {
    json_t *out = json_array();
    size_t n = json_is_array(paths) ? json_len(paths) : 0;
    size_t cap = n < (size_t)VS_MAX_PATHS ? n : (size_t)VS_MAX_PATHS;
    for (size_t i = 0; i < cap; ++i) {
        json_t *p = json_get(paths, i);
        const char *s = (p && p->type == JSON_STRING) ? p->str_val : "";
        char buf[8192];
        snprintf(buf, sizeof(buf), "- `%s`", s ? s : "");
        json_append(out, json_string(buf));
    }
    if (n > (size_t)VS_MAX_PATHS) {
        char buf[128];
        snprintf(buf, sizeof(buf), "- ... and %zu more", n - VS_MAX_PATHS);
        json_append(out, json_string(buf));
    }
    /* Join with a single newline. */
    size_t total = 1;
    for (size_t i = 0; i < json_len(out); ++i) {
        total += strlen(json_string_value(json_get(out, i)));
        if (i) total++;
    }
    char *joined = (char *)calloc(total + 1, 1);
    for (size_t i = 0; i < json_len(out); ++i) {
        if (i) strcat(joined, "\n");
        strcat(joined, json_string_value(json_get(out, i)));
    }
    json_t *result = json_string(joined);
    free(joined);
    json_free(out);
    return result;
}

int w9_verification_1c81c6_verify_on_stop_enabled_ex(const char *env_value,
                                                      json_t *config, int messaging_surface) {
    static const char *const FALSY[] = {"0", "false", "no", "off"};
    static const char *const TRUTHY[] = {"1", "true", "yes", "on"};
    if (env_value) {
        char *tok = vs_strip_lower(env_value);
        int answer = !vs_in(tok, FALSY, 4);
        free(tok);
        return answer;
    }
    json_t *agent_cfg = json_is_object(config) ? json_obj_get(config, "agent") : NULL;
    json_t *val = json_is_object(agent_cfg) ? json_obj_get(agent_cfg, "verify_on_stop") : NULL;
    if (val && val->type == JSON_BOOL) return val->bool_val ? 1 : 0;
    char *tok = (val && val->type == JSON_STRING) ? vs_strip_lower(val->str_val) : _strdup("");
    int answer;
    if (!strcmp(tok, "auto")) {
        answer = messaging_surface ? 0 : 1;
    } else {
        answer = vs_in(tok, TRUTHY, 4);
    }
    free(tok);
    return answer;
}

/* ── Fixture-shaped verification-stop ports ────────────────────────── */

static size_t vs_cp_len(const char *s) {
    size_t n = 0;
    for (size_t i = 0; s[i]; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}
static size_t vs_cp_prefix_bytes(const char *s, size_t cps) {
    size_t bytes = 0, seen = 0;
    while (s[bytes] && seen < cps) {
        unsigned char c = (unsigned char)s[bytes];
        size_t step = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                      (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        bytes += step;
        seen++;
    }
    return bytes;
}
static void vs_num_commas(long v, char *out, size_t outsz) {
    char digits[32];
    snprintf(digits, sizeof(digits), "%ld", v);
    bool neg = digits[0] == '-';
    const char *d = digits + (neg ? 1 : 0);
    size_t len = strlen(d);
    char tmp[64];
    size_t pos = 0;
    if (neg) tmp[pos++] = '-';
    for (size_t i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0) tmp[pos++] = ',';
        tmp[pos++] = d[i];
    }
    tmp[pos] = '\0';
    snprintf(out, outsz, "%s", tmp);
}
static char *vs_elision_marker(long omitted, long total) {
    char ob[32], tb[32];
    vs_num_commas(omitted, ob, sizeof(ob));
    vs_num_commas(total, tb, sizeof(tb));
    char *out = NULL;
    asprintf(&out,
        "\xe2\x9f\xaaSLERMES-CONTEXT-COMPRESSION: %s of %s chars omitted here by "
        "Slermes's context compressor.\xe2\x9f\xab", ob, tb);
    return out;
}
static char *vs_elide(const char *text, long limit) {
    size_t cps = vs_cp_len(text);
    if ((long)cps <= limit) return strdup(text);
    long total = (long)cps;
    char *marker_all = vs_elision_marker(total, total);
    long head_len = limit - (long)vs_cp_len(marker_all);
    if (head_len <= 0) return marker_all;
    size_t keep_bytes = vs_cp_prefix_bytes(text, (size_t)head_len);
    while (keep_bytes > 0 && (text[keep_bytes-1] == ' ' || text[keep_bytes-1] == '\t' ||
                               text[keep_bytes-1] == '\n' || text[keep_bytes-1] == '\r' ||
                               text[keep_bytes-1] == '\f' || text[keep_bytes-1] == '\v'))
        keep_bytes--;
    size_t kept_cps = 0;
    for (size_t i = 0; i < keep_bytes; i++)
        if (((unsigned char)text[i] & 0xC0) != 0x80) kept_cps++;
    /* len(kept) after rstrip may drop trailing bytes mid-cp — whitespace is ASCII so safe */
    char *marker = vs_elision_marker(total - (long)kept_cps, total);
    char *out = NULL;
    asprintf(&out, "%.*s%s", (int)keep_bytes, text, marker);
    free(marker_all);
    free(marker);
    return out;
}

/* PoP: vs_format_changed_paths_json @ agent/verification_stop.py:_format_changed_paths */
/* fx = {"paths": [str]} */
char *vs_format_changed_paths_json(const json_t *fx) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "paths") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    size_t count = (arr && arr->type == JSON_ARRAY) ? arr->c.count : 0;
    size_t show = count < 8 ? count : 8;
    for (size_t i = 0; i < show; i++) {
        const json_t *it = arr->c.items[i];
        const char *path = (it && it->type == JSON_STRING && it->str_val) ? it->str_val : "";
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = '\n';
            out[len] = '\0';
        }
        char seg[1400];
        snprintf(seg, sizeof(seg), "- `%s`", path);
        size_t sl = strlen(seg);
        if (len + sl + 1 > cap) { cap = (len + sl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, seg, sl);
        len += sl;
        out[len] = '\0';
    }
    if (count > 8) {
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = '\n';
            out[len] = '\0';
        }
        char seg[128];
        snprintf(seg, sizeof(seg), "- ... and %zu more", count - 8);
        size_t sl = strlen(seg);
        if (len + sl + 1 > cap) { cap = (len + sl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, seg, sl);
        len += sl;
        out[len] = '\0';
    }
    return out ? out : strdup("");
}

/* PoP: vs_is_non_code_path_json @ agent/verification_stop.py:_is_non_code_path */
/* fx = {"raw": str} — Path.suffix: last dot in final component; dotfiles have no suffix */
bool vs_is_non_code_path_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    /* final component after '/' (Windows Path also splits on '\\' — fixtures use '/') */
    const char *comp = raw;
    for (const char *q = raw; *q; q++)
        if (*q == '/' || *q == 92) comp = q + 1;
    /* suffix: dot index > 0 in component */
    const char *dot = NULL;
    for (const char *q = comp; *q; q++)
        if (*q == '.') dot = q;
    char suffix[64];
    suffix[0] = '\0';
    if (dot && dot != comp) {
        size_t pos = 0;
        for (const char *q = dot; *q && pos + 1 < sizeof(suffix); q++) {
            unsigned char c = (unsigned char)*q;
            suffix[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        suffix[pos] = '\0';
    }
    static const char *const EXTS[] = {
        ".adoc", ".asciidoc", ".csv", ".log", ".markdown", ".md", ".mdx",
        ".org", ".rst", ".text", ".tsv", ".txt", NULL};
    if (suffix[0]) {
        for (int i = 0; EXTS[i]; i++)
            if (strcmp(suffix, EXTS[i]) == 0) return true;
        return false;
    }
    /* name.lower() in filenames */
    char low[512];
    size_t pos = 0;
    for (const char *q = comp; *q && pos + 1 < sizeof(low); q++) {
        unsigned char c = (unsigned char)*q;
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    static const char *const NAMES[] = {
        "authors", "changelog", "codeowners", "contributors",
        "licence", "license", "notice", NULL};
    for (int i = 0; NAMES[i]; i++)
        if (strcmp(low, NAMES[i]) == 0) return true;
    return false;
}

/* PoP: vs_status_detail_json @ agent/verification_stop.py:_status_detail */
/* fx = {"status": {...}} */
char *vs_status_detail_json(const json_t *fx) {
    const json_t *status = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "status") : NULL;
    char statebuf[300];
    const char *state = "unverified";
    if (status && status->type == JSON_OBJECT) {
        const json_t *sv = json_obj_get(status, "status");
        bool falsy = !sv || sv->type == JSON_NULL ||
                     (sv->type == JSON_BOOL && !sv->bool_val) ||
                     (sv->type == JSON_NUMBER && sv->num_val == 0.0) ||
                     (sv->type == JSON_STRING && !(sv->str_val && sv->str_val[0]));
        if (!falsy) {
            if (sv->type == JSON_STRING) { snprintf(statebuf, sizeof(statebuf), "%s", sv->str_val); state = statebuf; }
            else if (sv->type == JSON_BOOL) state = "True";
            else if (sv->type == JSON_NUMBER) { snprintf(statebuf, sizeof(statebuf), "%.17g", sv->num_val); state = statebuf; }
        }
    }
    const json_t *evidence = NULL;
    if (status && status->type == JSON_OBJECT) {
        const json_t *ev = json_obj_get(status, "evidence");
        if (ev && ev->type == JSON_OBJECT && ev->c.count > 0) evidence = ev;
    }
    if (!evidence) return strdup(state);
    char *out = NULL;
    asprintf(&out, "%s", state);
    size_t len = strlen(out), cap = len + 1;
    #define VS_APPEND(s_) do { size_t _l = strlen(s_); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 64; out = (char *)realloc(out, cap); } memcpy(out + len, s_, _l); len += _l; out[len] = 0; } while (0)
    const json_t *cmd = json_obj_get(evidence, "canonical_command");
    bool cmd_falsy = !cmd || cmd->type == JSON_NULL ||
                     (cmd->type == JSON_BOOL && !cmd->bool_val) ||
                     (cmd->type == JSON_NUMBER && cmd->num_val == 0.0) ||
                     (cmd->type == JSON_STRING && !(cmd->str_val && cmd->str_val[0]));
    if (cmd_falsy) cmd = json_obj_get(evidence, "command");
    bool show_cmd = cmd && cmd->type != JSON_NULL &&
                    !(cmd->type == JSON_BOOL && !cmd->bool_val) &&
                    !(cmd->type == JSON_NUMBER && cmd->num_val == 0.0) &&
                    !(cmd->type == JSON_STRING && !(cmd->str_val && cmd->str_val[0]));
    if (show_cmd) {
        char cbuf[900];
        if (cmd->type == JSON_STRING) snprintf(cbuf, sizeof(cbuf), "%s", cmd->str_val ? cmd->str_val : "");
        else if (cmd->type == JSON_NUMBER) snprintf(cbuf, sizeof(cbuf), "%.17g", cmd->num_val);
        else if (cmd->type == JSON_BOOL) snprintf(cbuf, sizeof(cbuf), "True");
        else cbuf[0] = '\0';
        char seg[1100];
        snprintf(seg, sizeof(seg), "\nlast command `%s`", cbuf);
        VS_APPEND(seg);
    }
    const json_t *sumv = json_obj_get(evidence, "output_summary");
    char sumbuf[3000];
    sumbuf[0] = '\0';
    if (sumv && sumv->type == JSON_STRING && sumv->str_val) snprintf(sumbuf, sizeof(sumbuf), "%s", sumv->str_val);
    else if (sumv && sumv->type == JSON_NUMBER) snprintf(sumbuf, sizeof(sumbuf), "%.17g", sumv->num_val);
    else if (sumv && sumv->type == JSON_BOOL) snprintf(sumbuf, sizeof(sumbuf), "True");
    /* .strip() */
    const char *q = sumbuf;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t sl2 = strlen(q);
    while (sl2 > 0 && (q[sl2-1] == ' ' || q[sl2-1] == '\t' || q[sl2-1] == '\n' ||
                        q[sl2-1] == '\r' || q[sl2-1] == '\f' || q[sl2-1] == '\v')) sl2--;
    char summary[3000];
    if (sl2 >= sizeof(summary)) sl2 = sizeof(summary) - 1;
    memcpy(summary, q, sl2);
    summary[sl2] = '\0';
    if (summary[0]) {
        char *elided = vs_elide(summary, 1200);
        VS_APPEND("\nlast output:\n");
        VS_APPEND(elided);
        free(elided);
    }
    return out;
    #undef VS_APPEND
}
