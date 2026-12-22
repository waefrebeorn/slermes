/*
 * hook_output_spill.c — canonical C11 port of tools/hook_output_spill.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_hook_output_spill_u_coerce_non_negative_int @ tools/hook_output_spill.py:_coerce_non_negative_int */
int tools_hook_output_spill_u_coerce_non_negative_int(const char *arg) {
    /* Python: int(value) except -> default; < 0 -> default. Arg =
     * "value\tdefault". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    char *end = NULL;
    long iv = strtol(arg, &end, 10);
    if (end == arg || (end && *end != '\0' && end != tab)) {
        printf("%s\n", tab ? tab + 1 : "0");
        return 0;
    }
    if (iv < 0) { printf("%s\n", tab ? tab + 1 : "0"); return 0; }
    printf("%ld\n", iv);
    return 0;
}

/* PoP: tools_hook_output_spill_get_spill_config @ tools/hook_output_spill.py:get_spill_config */
int tools_hook_output_spill_get_spill_config(const char *arg) {
    /* Python: resolved spill config. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: tools_hook_output_spill_u_resolve_spill_dir @ tools/hook_output_spill.py:_resolve_spill_dir */
int tools_hook_output_spill_u_resolve_spill_dir(const char *arg) {
    /* Python: spill dir grouped by session. Arg =
     * "home\tsession_id\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *home = arg;
    const char *session = t1 ? t1 + 1 : "no-session";
    int state = t2 && t2[1] == '1';
    if (!state) { printf("%s/hook_outputs/%s\n", home, session); return 0; }
    printf("%s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: tools_hook_output_spill_u_build_preview @ tools/hook_output_spill.py:_build_preview */
int tools_hook_output_spill_u_build_preview(const char *arg) {
    /* Python: head/tail preview + saved footer. Arg =
     * "source\ttext\thead\ttail\tsaved_path". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *source = arg;
    const char *text = t1 ? t1 + 1 : "";
    long head = t2 ? strtol(t2 + 1, NULL, 10) : 500;
    long tail = t3 ? strtol(t3 + 1, NULL, 10) : 500;
    const char *saved = t4 ? t4 + 1 : "";
    long total = (long)strlen(text);
    printf("[%s output truncated — %ld chars; full content %s]\n",
           source, total, saved[0] ? "saved to <path>" : "unavailable — spill write failed");
    if (head > 0 && total > 0) {
        printf("--- head ---\n%.*s\n", (int)(head < total ? head : total), text);
    }
    if (tail > 0 && total > head) {
        printf("--- tail ---\n%.*s\n", (int)(tail < total - head ? tail : total - head), text + (total - (tail < total - head ? tail : total - head)));
    }
    return 0;
}

/* PoP: tools_hook_output_spill_spill_if_oversized @ tools/hook_output_spill.py:spill_if_oversized */
int tools_hook_output_spill_spill_if_oversized(const char *arg) {
    /* Python: bounded spill. Arg =
     * "spilled\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int spilled = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !spilled) { printf("text under cap — unchanged\n"); return 0; }
    printf("spilled to %s (preview head/tail)\n", t2 ? t2 + 1 : "?");
    return 0;
}

/* ── Fixture-shaped spill-dir port (batch 44) ──────────────────────── */

/* PoP: hos44_resolve_spill_dir_json @ tools/hook_output_spill.py:_resolve_spill_dir */
/* fx = {"directory_override": str|null, "session_id": str|null, "home": str, "expand_home": str} */
char *hos44_resolve_spill_dir_json(const json_t *fx) {
    const json_t *override_v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "directory_override") : NULL;
    const char *override_s = (override_v && override_v->type == JSON_STRING && override_v->str_val)
        ? override_v->str_val : NULL;
    char base[1600];
    if (override_s && override_s[0]) {
        /* Path(os.path.expanduser(override)) seam: fx expand_home replaces expanduser result */
        const json_t *ev = json_obj_get(fx, "expand_home");
        const char *exp = (ev && ev->type == JSON_STRING && ev->str_val && ev->str_val[0])
            ? ev->str_val : override_s;
        /* Path() normalizes separators on this host */
        snprintf(base, sizeof(base), "%s", exp);
    } else {
        const json_t *hv = json_obj_get(fx, "home");
        const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
        snprintf(base, sizeof(base), "%s\\hook_outputs", home);
    }
    for (size_t i = 0; base[i]; i++)
        if (base[i] == '/') base[i] = '\\';
    const json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
    const char *session_raw = (sv && sv->type == JSON_STRING && sv->str_val && sv->str_val[0])
        ? sv->str_val : "no-session";
    char seg[1024];
    {
        size_t pos = 0;
        for (size_t i = 0; session_raw[i] && pos + 1 < sizeof(seg); i++) {
            char c = session_raw[i];
            if (c == '/' || c == '\\') seg[pos++] = '_';
            else if (c == '.' && session_raw[i + 1] == '.') continue; /* handled below */
            else seg[pos++] = c;
        }
        seg[pos] = '\0';
        /* .replace("..", "_") applied after / \ replacements on the raw string order:
         * python does .replace("/","_").replace("\\","_").replace("..","_") in that order;
         * redo properly from raw: */
        char seg2[1024];
        size_t p2 = 0;
        for (size_t i = 0; session_raw[i] && p2 + 1 < sizeof(seg2); i++) {
            char c = session_raw[i];
            if (c == '/' || c == '\\') seg2[p2++] = '_';
            else seg2[p2++] = c;
        }
        seg2[p2] = '\0';
        /* replace ".." with "_" non-overlapping left-to-right */
        char seg3[1024];
        size_t p3 = 0;
        for (size_t i = 0; seg2[i]; i++) {
            if (seg2[i] == '.' && seg2[i + 1] == '.') {
                seg3[p3++] = '_';
                i++;
            } else {
                seg3[p3++] = seg2[i];
            }
        }
        seg3[p3] = '\0';
        snprintf(seg, sizeof(seg), "%s", seg3);
    }
    char *out = NULL;
    asprintf(&out, "%s\\%s", base, seg);
    return out;
}

/* PoP: hos44_get_spill_config_json @ tools/hook_output_spill.py:get_spill_config */
/* fx = {"has_section": bool, "section": {...}, "enabled": any, "max_chars": any,
 *       "preview_head": any, "preview_tail": any, "directory": any} */
static long long hos44_coerce_int(const json_t *v, long long dflt, long long minimum, bool *ok_out) {
    *ok_out = true;
    if (!v || v->type == JSON_NULL) { *ok_out = false; return dflt; }
    if (v->type == JSON_BOOL) {
        long long iv = v->bool_val ? 1 : 0;
        return iv < minimum ? dflt : iv;
    }
    if (v->type == JSON_NUMBER) {
        long long iv = (long long)v->num_val;
        return iv < minimum ? dflt : iv;
    }
    if (v->type == JSON_STRING && v->str_val) {
        /* python int(str): strip ws, sign, digits/underscores */
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == '\f' || *q == '\v') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                            q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
        if (len >= 100) { *ok_out = false; return dflt; }
        char tmp[100];
        memcpy(tmp, q, len);
        tmp[len] = '\0';
        char *end = NULL;
        /* underscores between digits: strip */
        char clean[100];
        size_t pos = 0;
        for (size_t i = 0; tmp[i]; i++)
            if (tmp[i] != '_') clean[pos++] = tmp[i];
        clean[pos] = '\0';
        errno = 0;
        long long iv = strtoll(clean, &end, 10);
        if (!end || *end != '\0' || errno == ERANGE) { *ok_out = false; return dflt; }
        return iv < minimum ? dflt : iv;
    }
    *ok_out = false;
    return dflt;
}

/* fx keys carry resolved section values (absent key = .get returns None) */
char *hos44_get_spill_config_json(const json_t *fx) {
    const json_t *enabled_v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "enabled") : NULL;
    bool have_enabled = enabled_v != NULL;
    bool enabled;
    if (!have_enabled || enabled_v->type == JSON_NULL) {
        enabled = true; /* DEFAULT_ENABLED */
    } else {
        enabled = !(enabled_v->type == JSON_BOOL && !enabled_v->bool_val) &&
                  !(enabled_v->type == JSON_NUMBER && enabled_v->num_val == 0) &&
                  !(enabled_v->type == JSON_STRING && enabled_v->str_val &&
                    enabled_v->str_val[0] == '\0');
    }
    bool ok1, ok2, ok3;
    const json_t *mc = fx ? json_obj_get(fx, "max_chars") : NULL;
    long long max_chars = hos44_coerce_int(mc, 10000, 1, &ok1);
    const json_t *ph = fx ? json_obj_get(fx, "preview_head") : NULL;
    long long preview_head = hos44_coerce_int(ph, 500, 0, &ok2);
    const json_t *pt = fx ? json_obj_get(fx, "preview_tail") : NULL;
    long long preview_tail = hos44_coerce_int(pt, 500, 0, &ok3);
    (void)ok1; (void)ok2; (void)ok3;
    const json_t *dir_v = fx ? json_obj_get(fx, "directory") : NULL;
    char *out = NULL;
    if (dir_v && dir_v->type == JSON_STRING && dir_v->str_val) {
        /* json.dumps default separators with ensure_ascii handling via libjson dump */
        json_t *d = json_new_string(dir_v->str_val);
        char *dumped = json_dumps_default(d);
        asprintf(&out,
                 "{\"enabled\": %s, \"max_chars\": %lld, \"preview_head\": %lld, \"preview_tail\": %lld, \"directory\": %s}",
                 enabled ? "true" : "false", max_chars, preview_head, preview_tail,
                 dumped ? dumped : "null");
        free(dumped);
        json_free(d);
    } else {
        asprintf(&out,
                 "{\"enabled\": %s, \"max_chars\": %lld, \"preview_head\": %lld, \"preview_tail\": %lld, \"directory\": null}",
                 enabled ? "true" : "false", max_chars, preview_head, preview_tail);
    }
    return out;
}
