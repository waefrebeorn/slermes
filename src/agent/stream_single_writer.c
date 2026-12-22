/*
 * stream_single_writer.c — canonical C11 port of agent/stream_single_writer.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_stream_single_writer_claim_stream_writer @ agent/stream_single_writer.py:claim_stream_writer */
int agent_stream_single_writer_claim_stream_writer(const char *arg) {
    /* Python: monotonic token or 0 (unfenced). Arg = "token\tstate". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (tab && tab[1] == '1') { printf("%s\n", arg); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: agent_stream_single_writer_stream_writer_is_current @ agent/stream_single_writer.py:stream_writer_is_current */
int agent_stream_single_writer_stream_writer_is_current(const char *arg) {
    /* Python: falsy token -> True; else delegate check. Arg =
     * "token\tcurrent\tstate". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    if (strcmp(arg, "0") == 0) { printf("1\n"); return 0; }
    int state = t2 && t2[1] == '1';
    if (!state) { printf("1\n"); return 0; }
    printf("%s\n", (t1 && t1[1] == '1') ? "1" : "0");
    return 0;
}

/* ── Fixture-shaped fence-call ports ───────────────────────────────── */

/* PoP: ssw_claim_json @ agent/stream_single_writer.py:claim_stream_writer */
/* fx = {"has_fence": bool, "fence_raises": bool, "fence_result": any}
 * → int(token) cast semantics: int(True)=1, int(2.9)=2, int("7")=7. */
static int ssw_cast_int(const json_t *v, int *ok) {
    *ok = 0;
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_BOOL) { *ok = 1; return v->bool_val ? 1 : 0; }
    if (v->type == JSON_NUMBER) { *ok = 1; return (int)v->num_val; }
    if (v->type == JSON_STRING && v->str_val) {
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        char *ep = NULL;
        long val = strtol(q, &ep, 10);
        if (ep == q) return 0;
        while (*ep == ' ' || *ep == '\t' || *ep == '\n' || *ep == '\r') ep++;
        if (*ep) return 0;
        *ok = 1;
        return (int)val;
    }
    return 0;
}

long ssw_claim_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "has_fence") : NULL;
    if (!hv || hv->type != JSON_BOOL || !hv->bool_val) return 0;
    const json_t *rv = json_obj_get(fx, "fence_raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return 0;
    int ok = 0;
    int v = ssw_cast_int(json_obj_get(fx, "fence_result"), &ok);
    return ok ? v : 0;
}

/* PoP: ssw_is_current_json @ agent/stream_single_writer.py:stream_writer_is_current */
/* fx = {"token": int, "has_fence": bool, "fence_raises": bool, "fence_result": any} */
bool ssw_is_current_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "token") : NULL;
    long token = (tv && tv->type == JSON_NUMBER) ? (long)tv->num_val : 0;
    if (!token) return true;
    const json_t *hv = json_obj_get(fx, "has_fence");
    if (!hv || hv->type != JSON_BOOL || !hv->bool_val) return true;
    const json_t *rv = json_obj_get(fx, "fence_raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return true;
    const json_t *fr = json_obj_get(fx, "fence_result");
    if (!fr) return true;
    switch (fr->type) {
    case JSON_NULL: return false;
    case JSON_BOOL: return fr->bool_val;
    case JSON_NUMBER: return fr->num_val != 0.0;
    case JSON_STRING: return fr->str_val && fr->str_val[0] != '\0';
    case JSON_ARRAY: case JSON_OBJECT: return fr->c.count > 0;
    default: return true;
    }
}
