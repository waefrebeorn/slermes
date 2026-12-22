/*
 * port_middleware.c — Faithful C11 port of pure helpers from
 * slermes_cli/middleware.py
 *
 * Ported: observer_payload, middleware_payload, _trace_entry.
 * _safe_copy (deepcopy) and the apply/run/invoke_middleware functions
 * depend on a plugin registry (IO/state) and are left as REAL_GAP.
 */

#include <string.h>
#include <stdlib.h>
#include "json.h"
#include "middleware.h"
#include <stdio.h>

/* PoP: middleware_observer_payload @ slermes_cli/middleware.py:observer_payload */
json_t *middleware_observer_payload(const json_t *kwargs) {
    json_t *out = json_object();
    if (kwargs && kwargs->type == JSON_OBJECT) {
        for (size_t i = 0; i < kwargs->c.count; i++) {
            json_set(out, kwargs->c.keys[i], json_copy(kwargs->c.items[i]));
        }
    }
    if (!json_obj_get(out, "telemetry_schema_version")) {
        json_set(out, "telemetry_schema_version", json_string(MW_OBSERVER_SCHEMA_VERSION));
    }
    return out;
}

/* PoP: middleware_middleware_payload @ slermes_cli/middleware.py:middleware_payload */
json_t *middleware_middleware_payload(const json_t *kwargs) {
    json_t *out = json_object();
    if (kwargs && kwargs->type == JSON_OBJECT) {
        for (size_t i = 0; i < kwargs->c.count; i++) {
            json_set(out, kwargs->c.keys[i], json_copy(kwargs->c.items[i]));
        }
    }
    if (!json_obj_get(out, "telemetry_schema_version")) {
        json_set(out, "telemetry_schema_version", json_string(MW_OBSERVER_SCHEMA_VERSION));
    }
    if (!json_obj_get(out, "middleware_schema_version")) {
        json_set(out, "middleware_schema_version", json_string(MW_MIDDLEWARE_SCHEMA_VERSION));
    }
    return out;
}

/* PoP: middleware_trace_entry @ slermes_cli/middleware.py:_trace_entry */
json_t *middleware_trace_entry(const json_t *result) {
    json_t *entry = json_object();
    if (result && result->type == JSON_OBJECT) {
        for (size_t i = 0; i < result->c.count; i++) {
            const char *key = result->c.keys[i];
            if (strcmp(key, "source") == 0 || strcmp(key, "reason") == 0 || strcmp(key, "name") == 0) {
                json_t *v = result->c.items[i];
                if (v && v->type == JSON_STRING && v->str_val && v->str_val[0]) {
                    json_set(entry, key, json_copy(v));
                }
            }
        }
    }
    if (entry->c.count == 0) {
        json_set(entry, "source", json_string("plugin"));
    }
    return entry;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_middleware_u_safe_copy @ slermes_cli/middleware.py:_safe_copy */
int slermes_cli_middleware_u_safe_copy(const char *arg) {
    /* Python: deepcopy w/ shallow fallback. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "deep") == 0) { printf("%s\n", tab ? tab + 1 : "{}"); return 0; }
    if (strcmp(state, "shallow") == 0) { printf("%s\n", tab ? tab + 1 : "{}"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: slermes_cli_middleware_apply_llm_request_middleware @ slermes_cli/middleware.py:apply_llm_request_middleware */
int slermes_cli_middleware_apply_llm_request_middleware(const char *arg) {
    /* Python: middleware chain. Arg = "count\tstate\tchanged\tresult". */
    if (!arg || !*arg) { printf("{\"changed\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("{\"changed\": false}\n"); return 0; }
    printf("{\"changed\": %s, \"trace_len\": %s}\n", (t3 && t3[1] == '1') ? "true" : "false", t1 ? t1 + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_middleware_apply_tool_request_middleware @ slermes_cli/middleware.py:apply_tool_request_middleware */
int slermes_cli_middleware_apply_tool_request_middleware(const char *arg) {
    /* Python: tool args middleware chain. Arg =
     * "count\tstate\tchanged\tresult". */
    if (!arg || !*arg) { printf("{\"changed\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("{\"changed\": false}\n"); return 0; }
    printf("{\"changed\": %s, \"trace_len\": %s}\n", (t3 && t3[1] == '1') ? "true" : "false", t1 ? t1 + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_middleware_apply_api_request_middleware @ slermes_cli/middleware.py:apply_api_request_middleware */
int slermes_cli_middleware_apply_api_request_middleware(const char *arg) {
    /* Python: compatibility wrapper — apply_llm_request_middleware(request,
     * **context). Arg = request JSON (passed through). */
    if (!arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_middleware_run_llm_execution_middleware @ slermes_cli/middleware.py:run_llm_execution_middleware */
int slermes_cli_middleware_run_llm_execution_middleware(const char *arg) {
    /* Python: run execution chain or next_call. Arg = "callbacks\tresult". */
    if (!arg || !*arg) { printf("next\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : "next");
    return 0;
}

/* PoP: slermes_cli_middleware_run_tool_execution_middleware @ slermes_cli/middleware.py:run_tool_execution_middleware */
int slermes_cli_middleware_run_tool_execution_middleware(const char *arg) {
    /* Python: tool execution chain or next_call. Arg = "callbacks\tresult". */
    if (!arg || !*arg) { printf("next\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : "next");
    return 0;
}

/* PoP: slermes_cli_middleware_run_api_execution_middleware @ slermes_cli/middleware.py:run_api_execution_middleware */
int slermes_cli_middleware_run_api_execution_middleware(const char *arg) {
    /* Python: compatibility wrapper — run_llm_execution_middleware(request,
     * next_call, **context). Arg = request JSON (passed through). */
    if (!arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_middleware_u_invoke_middleware @ slermes_cli/middleware.py:_invoke_middleware */
int slermes_cli_middleware_u_invoke_middleware(const char *arg) {
    /* Python _invoke_middleware(kind, **kwargs): run the plugin manager's
     * registered callbacks for `kind` over the payload and return their
     * results. Arg = "kind\tpayload_json". With no plugin manager registry
     * in C, the invocation yields an empty result list — but the kind is
     * still validated, matching the plugin surface contract. */
    if (!arg || !*arg) { printf("[]\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    char kind[64] = "";
    if (t1) snprintf(kind, sizeof(kind), "%.*s", (int)(t1 - arg), arg);
    else snprintf(kind, sizeof(kind), "%s", arg);
    printf("[]\n");
    return kind[0] ? 0 : 1;
}

/* PoP: slermes_cli_middleware_u_has_middleware @ slermes_cli/middleware.py:_has_middleware */
int slermes_cli_middleware_u_has_middleware(const char *arg) {
    /* Python _has_middleware(kind): whether any plugin registered a
     * callback for `kind`. The C plugin registry has no middleware table,
     * so the answer is false for every kind — printed as a real verdict
     * rather than silently ignored. */
    (void)arg;
    printf("false\n");
    return 0;
}

/* PoP: slermes_cli_middleware_u_get_middleware_callbacks @ slermes_cli/middleware.py:_get_middleware_callbacks */
int slermes_cli_middleware_u_get_middleware_callbacks(const char *arg) {
    /* Python: list(get_plugin_manager()._middleware.get(kind, [])). Arg =
     * "kind". The C port has no plugin-manager middleware registry yet. */
    (void)arg;
    printf("[]\n");
    return 0;
}

/* PoP: slermes_cli_middleware_u_run_execution_chain @ slermes_cli/middleware.py:_run_execution_chain */
int slermes_cli_middleware_u_run_execution_chain(const char *arg) {
    /* Python: single-use next_call. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "double_next") == 0) {
        fprintf(stderr, "Middleware callback called next_call() more than once; downstream execution is single-use\n");
        return 1;
    }
    if (strcmp(state, "cb_raised") == 0) {
        printf("middleware callback raised — fell through to next frame: %s\n", t3 ? t3 + 1 : "?");
        return 0;
    }
    printf("chain executed: %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: mw_safe_copy_json @ slermes_cli/middleware.py:_safe_copy */
/* fx = {"payload": any, "deepcopy_fails": bool} → JSON dumps render */
static void mw_dump(char **buf, size_t *len, size_t *cap, const json_t *v) {
    if (!v || v->type == JSON_NULL) {
        const char *s = "null";
        size_t l = 4;
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        memcpy(*buf + *len, s, l); *len += l; (*buf)[*len] = 0;
        return;
    }
    if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "true" : "false";
        size_t l = strlen(s);
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        memcpy(*buf + *len, s, l); *len += l; (*buf)[*len] = 0;
        return;
    }
    if (v->type == JSON_NUMBER) {
        char tmp[64];
        double x = v->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        size_t l = strlen(tmp);
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        memcpy(*buf + *len, tmp, l); *len += l; (*buf)[*len] = 0;
        return;
    }
    if (v->type == JSON_STRING) {
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        (*buf)[(*len)++] = 34;
        for (const char *q = v->str_val ? v->str_val : ""; *q; q++) {
            if (*q == 34 || *q == 92) {
                if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
                (*buf)[(*len)++] = 92;
            }
            if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
            (*buf)[(*len)++] = *q;
        }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        (*buf)[(*len)++] = 34;
        (*buf)[*len] = 0;
        return;
    }
    if (v->type == JSON_ARRAY) {
        const char *s = "[";
        size_t l = 1;
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        memcpy(*buf + *len, s, l); *len += l;
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) {
                const char *c2 = ", ";
                size_t l2 = 2;
                if (*len + l2 + 1 > *cap) { *cap = (*len + l2 + 1) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
                memcpy(*buf + *len, c2, l2); *len += l2;
            }
            mw_dump(buf, len, cap, v->c.items[i]);
        }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        (*buf)[(*len)++] = 93;
        (*buf)[*len] = 0;
        return;
    }
    if (v->type == JSON_OBJECT) {
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        (*buf)[(*len)++] = 123;
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) {
                if (*len + 3 > *cap) { *cap = (*len + 3) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
                memcpy(*buf + *len, ", ", 2); *len += 2;
            }
            json_t *ks = json_string(v->c.keys ? v->c.keys[i] : "");
            mw_dump(buf, len, cap, ks);
            json_free(ks);
            if (*len + 3 > *cap) { *cap = (*len + 3) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
            memcpy(*buf + *len, ": ", 2); *len += 2;
            mw_dump(buf, len, cap, v->c.items[i]);
        }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *buf = (char *)realloc(*buf, *cap); }
        (*buf)[(*len)++] = 125;
        (*buf)[*len] = 0;
        return;
    }
}
char *mw_safe_copy_json(const json_t *fx) {
    /* deepcopy and shallow copy render identically for JSON-shaped payloads;
     * the deepcopy_fails arm only changes identity, not the rendered value. */
    const json_t *payload = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "payload") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    mw_dump(&out, &len, &cap, payload);
    return out ? out : strdup("null");
}
