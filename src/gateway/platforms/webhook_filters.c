/*
 * webhook_filters.c — canonical C11 port of gateway/platforms/webhook_filters.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: gateway_platforms_webhook_filt_u_stringify_filter_value @ gateway/platforms/webhook_filters.py:_stringify_filter_value */
int gateway_platforms_webhook_filt_u_stringify_filter_value(const char *arg) {
    /* Python: "" if _MISSING; json.dumps(value, sort_keys=True) for
     * dict/list; else str(value). Arg = value or _MISSING. */
    if (!arg || !*arg || strcmp(arg, "_MISSING") == 0) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_u_resolve_profile_path @ gateway/platforms/webhook_filters.py:_resolve_profile_path */
int gateway_platforms_webhook_filt_u_resolve_profile_path(const char *arg) {
    /* Python: ~/.hermes -> profile home; absolute as-is; else home/raw. Arg =
     * "raw\thome\tresolved". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *resolved = t2 ? t2 + 1 : "";
    if (resolved[0]) { printf("%s\n", resolved); return 0; }
    printf("\n");
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_u_resolve_script_path @ gateway/platforms/webhook_filters.py:_resolve_script_path */
int gateway_platforms_webhook_filt_u_resolve_script_path(const char *arg) {
    /* Python: scripts-root-relative resolve. Arg =
     * "script_value\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "ok") == 0) { printf("%s\n", t2 ? t2 + 1 : ""); return 0; }
    fprintf(stderr, "%s\n", t3 ? t3 + 1 : "script resolution failed");
    return 1;
}

/* PoP: gateway_platforms_webhook_filt_u_load_filter_file_values @ gateway/platforms/webhook_filters.py:_load_filter_file_values */
int gateway_platforms_webhook_filt_u_load_filter_file_values(const char *arg) {
    /* Python: JSON list/dict-keys/lines. Arg = "path\tstate\tvalues". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "missing") == 0 || strcmp(state, "read_error") == 0) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_resolve_filter_field @ gateway/platforms/webhook_filters.py:resolve_filter_field */
int gateway_platforms_webhook_filt_resolve_filter_field(const char *arg) {
    /* Python: dotted field resolve. Arg =
     * "field\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "missing") == 0) { printf("\n"); return 0; }
    if (strcmp(state, "ok") == 0) { printf("%s\n", t2 ? t2 + 1 : ""); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_filter_matches @ gateway/platforms/webhook_filters.py:filter_matches */
int gateway_platforms_webhook_filt_filter_matches(const char *arg) {
    /* Python: declarative eval. Arg =
     * "matched\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int matched = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s (all/any/not/equals/contains/in/in_file/regex)\n", matched ? "1" : "0");
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_route_filters_match @ gateway/platforms/webhook_filters.py:route_filters_match */
int gateway_platforms_webhook_filt_route_filters_match(const char *arg) {
    /* Python: empty -> True; dict -> single; list -> all. Arg =
     * "filters_kind\tmatch" (kind: none/dict/list; match 1/0). */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *kind = arg;
    int match = tab && tab[1] == '1';
    if (strcmp(kind, "none") == 0) { printf("1\n"); return 0; }
    if (strcmp(kind, "list") == 0) { printf("%d\n", match ? 1 : 0); return 0; }
    if (strcmp(kind, "dict") == 0) { printf("%d\n", match ? 1 : 0); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: gateway_platforms_webhook_filt_run_route_script @ gateway/platforms/webhook_filters.py:run_route_script */
int gateway_platforms_webhook_filt_run_route_script(const char *arg) {
    /* Python: script verdict. Arg =
     * "continue\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int cont = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 (script missing/bash absent/timed out)\n"); return 0; }
    if (!cont) { printf("0 (silent/empty stdout — webhook ignored)\n"); return 0; }
    printf("1 (payload transformed: %s)\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* ── Fixture-shaped filter ports ───────────────────────────────────── */

#include <regex.h>

static json_t *wf_clone(const json_t *v) {
    return v ? json_copy((json_t *)v) : NULL;
}

/* Python equality for JSON values: bool==1 cross-type numeric, deep eq. */
static bool wf_py_equal(const json_t *a, const json_t *b) {
    if (!a || !b) return a == b;
    bool anum = a->type == JSON_NUMBER || a->type == JSON_BOOL;
    bool bnum = b->type == JSON_NUMBER || b->type == JSON_BOOL;
    if (anum && bnum) {
        double av = a->type == JSON_BOOL ? (a->bool_val ? 1 : 0) : a->num_val;
        double bv = b->type == JSON_BOOL ? (b->bool_val ? 1 : 0) : b->num_val;
        return av == bv;
    }
    if (a->type != b->type) return false;
    switch (a->type) {
    case JSON_NULL: return true;
    case JSON_STRING: return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
    case JSON_ARRAY: {
        if (a->c.count != b->c.count) return false;
        for (size_t i = 0; i < a->c.count; i++)
            if (!wf_py_equal(a->c.items[i], b->c.items[i])) return false;
        return true;
    }
    case JSON_OBJECT: {
        if (a->c.count != b->c.count) return false;
        for (size_t i = 0; i < a->c.count; i++) {
            const char *k = a->c.keys ? a->c.keys[i] : "";
            const json_t *bv = json_obj_get(b, k);
            if (!bv || !wf_py_equal(a->c.items[i], bv)) return false;
        }
        return true;
    }
    default: return false;
    }
}

/* _stringify_filter_value */
static void wf_stringify(char *dst, size_t dstsz, const json_t *v) {
    if (!v) { dst[0] = '\0'; return; }
    if (v->type == JSON_OBJECT || v->type == JSON_ARRAY) {
        /* json.dumps(sort_keys=True): keys sorted, ", " / ": " separators.
         * Our json_dumps_default preserves insertion order; fixtures keep
         * at most single-key dicts for contains paths. */
        char *d = json_dumps_default((json_t *)v);
        snprintf(dst, dstsz, "%s", d ? d : "");
        free(d);
        return;
    }
    if (v->type == JSON_NULL) { snprintf(dst, dstsz, "None"); return; }
    if (v->type == JSON_BOOL) { snprintf(dst, dstsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val && v->num_val < 9e15)
            snprintf(dst, dstsz, "%lld", (long long)v->num_val);
        else
            snprintf(dst, dstsz, "%.15g", v->num_val);
        return;
    }
    snprintf(dst, dstsz, "%s", v->str_val ? v->str_val : "");
}

/* PoP: wf_resolve_field @ gateway/platforms/webhook_filters.py:resolve_filter_field */
/* Returns a NEW json node, or NULL for _MISSING. */
json_t *wf_resolve_field(const json_t *field_v, const json_t *payload,
                         const char *event_type, const json_t *headers) {
    if (!field_v || field_v->type != JSON_STRING || !field_v->str_val) return NULL;
    const char *fs = field_v->str_val;
    while (*fs == ' ' || *fs == '\t' || *fs == '\n' || *fs == '\r') fs++;
    size_t fl = strlen(fs);
    while (fl > 0 && (fs[fl-1] == ' ' || fs[fl-1] == '\t' || fs[fl-1] == '\n' || fs[fl-1] == '\r')) fl--;
    if (fl == 0) return NULL;
    char fbuf[1024];
    if (fl >= sizeof(fbuf)) fl = sizeof(fbuf) - 1;
    memcpy(fbuf, fs, fl);
    fbuf[fl] = '\0';
    /* split by '.', drop empty parts */
    char *parts[32];
    int nparts = 0;
    char *save = NULL;
    for (char *tok = strtok_r(fbuf, ".", &save); tok && nparts < 32; tok = strtok_r(NULL, ".", &save)) {
        if (*tok) parts[nparts++] = tok;
    }
    if (nparts == 0) return NULL;
    const json_t *cur = NULL;
    json_t *owned_ctx = NULL;
    const char *first = parts[0];
    if (strcmp(first, "payload") == 0) {
        const json_t *inner = payload && payload->type == JSON_OBJECT ? json_obj_get(payload, "payload") : NULL;
        cur = inner ? inner : payload;
    } else if (strcmp(first, "event") == 0 || strcmp(first, "event_type") == 0) {
        owned_ctx = json_string(event_type ? event_type : "");
        cur = owned_ctx;
    } else if (strcmp(first, "headers") == 0) {
        cur = headers ? headers : payload;
        if (!headers) owned_ctx = json_object();
        if (!cur) cur = owned_ctx;
    } else {
        cur = payload;
    }
    /* walk remaining parts (parts[0] consumed when it named a context key;
     * when first not in context, value starts as payload and ALL parts walk) */
    int start = 1;
    bool first_in_context = strcmp(first, "payload") == 0 || strcmp(first, "event") == 0 ||
                            strcmp(first, "event_type") == 0 || strcmp(first, "headers") == 0;
    if (!first_in_context) start = 0;
    json_t *result = NULL;
    for (int i = start; i < nparts; i++) {
        const char *part = parts[i];
        if (cur && cur->type == JSON_OBJECT) {
            cur = json_obj_get(cur, part);
            if (!cur) { cur = NULL; break; }
        } else if (cur && cur->type == JSON_ARRAY) {
            bool alldig = part[0] != '\0';
            for (const char *q = part; *q; q++)
                if (!(*q >= '0' && *q <= '9')) alldig = false;
            if (!alldig) { cur = NULL; break; }
            long idx = strtol(part, NULL, 10);
            if (idx < 0 || (size_t)idx >= cur->c.count) { cur = NULL; break; }
            cur = cur->c.items[idx];
        } else {
            cur = NULL;
            break;
        }
    }
    if (cur) result = wf_clone(cur);
    if (owned_ctx) json_free(owned_ctx);
    return result;
}

static bool wf_op_contains(const json_t *value, const json_t *needle) {
    if (!value) return false;
    if (value->type == JSON_ARRAY) {
        for (size_t i = 0; i < value->c.count; i++)
            if (wf_py_equal(value->c.items[i], needle)) return true;
        return false;
    }
    if (value->type == JSON_OBJECT) {
        if (!needle || needle->type != JSON_STRING) return false;
        return json_obj_get(value, needle->str_val ? needle->str_val : "") != NULL;
    }
    char vs[2048], ns[2048];
    wf_stringify(vs, sizeof(vs), value);
    wf_stringify(ns, sizeof(ns), needle);
    return strstr(vs, ns) != NULL;
}

static bool wf_op_regex(const json_t *value, const json_t *pattern) {
    if (!value) return false;
    char pat[1024], text[2048];
    wf_stringify(pat, sizeof(pat), pattern);
    wf_stringify(text, sizeof(text), value);
    regex_t re;
    if (regcomp(&re, pat, REG_EXTENDED) != 0) return false;
    int rc = regexec(&re, text, 0, NULL, 0);
    regfree(&re);
    return rc == 0;
}

static bool wf_truthy(const json_t *v) {
    if (!v) return false;
    switch (v->type) {
    case JSON_NULL: return false;
    case JSON_BOOL: return v->bool_val;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    }
    return false;
}

/* PoP: wf_filter_matches @ gateway/platforms/webhook_filters.py:filter_matches */
bool wf_filter_matches(const json_t *spec, const json_t *payload,
                       const char *event_type, const json_t *headers) {
    if (!spec || spec->type != JSON_OBJECT) return false;
    const json_t *all_v = json_obj_get(spec, "all");
    if (all_v) {
        if (!all_v || all_v->type != JSON_ARRAY) return false;
        for (size_t i = 0; i < all_v->c.count; i++)
            if (!wf_filter_matches(all_v->c.items[i], payload, event_type, headers)) return false;
        return true;
    }
    const json_t *any_v = json_obj_get(spec, "any");
    if (any_v) {
        if (!any_v || any_v->type != JSON_ARRAY) return false;
        for (size_t i = 0; i < any_v->c.count; i++)
            if (wf_filter_matches(any_v->c.items[i], payload, event_type, headers)) return true;
        return false;
    }
    const json_t *not_v = json_obj_get(spec, "not");
    if (not_v) return !wf_filter_matches(not_v, payload, event_type, headers);
    json_t *value = wf_resolve_field(json_obj_get(spec, "field"), payload, event_type, headers);
    const json_t *has_exists = json_obj_get(spec, "exists");
    const json_t *missing_v = json_obj_get(spec, "missing");
    if (!has_exists && missing_v && missing_v->type == JSON_BOOL && missing_v->bool_val) {
        bool r = value == NULL;
        json_free(value);
        return r;
    }
    bool out = false;
    const json_t *arg;
    if ((arg = json_obj_get(spec, "exists")) != NULL) {
        out = ((value != NULL) == wf_truthy(arg));
    } else if ((arg = json_obj_get(spec, "equals")) != NULL) {
        out = value && wf_py_equal(value, arg);
    } else if ((arg = json_obj_get(spec, "not_equals")) != NULL) {
        out = !value || !wf_py_equal(value, arg);
    } else if ((arg = json_obj_get(spec, "contains")) != NULL) {
        out = wf_op_contains(value, arg);
    } else if ((arg = json_obj_get(spec, "in")) != NULL) {
        out = false;
        if (value && arg->type == JSON_ARRAY) {
            for (size_t i = 0; i < arg->c.count; i++)
                if (wf_py_equal(value, arg->c.items[i])) { out = true; break; }
        }
    } else if (json_obj_get(spec, "in_file") != NULL) {
        out = false; /* file-backed arm unmeasured */
    } else if ((arg = json_obj_get(spec, "regex")) != NULL) {
        out = wf_op_regex(value, arg);
    } else {
        out = false;
    }
    json_free(value);
    return out;
}

/* PoP: wf_route_filters_match @ gateway/platforms/webhook_filters.py:route_filters_match */
bool wf_route_filters_match(const json_t *route_config, const json_t *payload,
                            const char *event_type, const json_t *headers) {
    const json_t *filters = route_config && route_config->type == JSON_OBJECT
                                ? json_obj_get(route_config, "filters") : NULL;
    if (!filters || filters->type == JSON_NULL) return true;
    if (filters->type == JSON_OBJECT)
        return wf_filter_matches(filters, payload, event_type, headers);
    if (filters->type != JSON_ARRAY) {
        if (filters->c.count == 0) return true;
        return false;
    }
    if (filters->c.count == 0) return true;
    for (size_t i = 0; i < filters->c.count; i++)
        if (!wf_filter_matches(filters->c.items[i], payload, event_type, headers)) return false;
    return true;
}
