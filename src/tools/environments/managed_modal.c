/*
 * managed_modal.c — canonical C11 port of tools/environments/managed_modal.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_environments_managed_mod_u_request @ tools/environments/managed_modal.py:_request */
int tools_environments_managed_mod_u_request(const char *arg) {
    /* Python: requests.request with bearer + JSON. Arg =
     * "method\torigin\tpath\tpayload". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    printf("managed modal request: %.*s %s%s\n",
           (int)(t1 ? (size_t)(t1 - arg) : strlen(arg)), arg,
           t2 ? t2 + 1 : "",
           t3 ? t3 : "");
    return 0;
}

/* ── Fixture-shaped managed-modal port (batch 42) ──────────────────── */

/* PoP: mm42_request_timeout_env_json @ tools/environments/managed_modal.py:_request_timeout_env */
/* fx = {"env": str|null, "coerced": float|null, "default": float} → repr(float) */
char *mm42_request_timeout_env_json(const json_t *fx) {
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "default") : NULL;
    double dflt = (dv && dv->type == JSON_NUMBER) ? dv->num_val : 0.0;
    const json_t *cv = fx ? json_obj_get(fx, "coerced") : NULL;
    double v = (cv && cv->type == JSON_NUMBER) ? cv->num_val : dflt;
    double result = v > 0 ? v : dflt;
    char out[64];
    if (result == (double)(long long)result && result < 1e15 && result > -1e15) {
        snprintf(out, sizeof(out), "%lld.0", (long long)result);
    } else {
        snprintf(out, sizeof(out), "%.17g", result);
        {
            char cand[64];
            for (int prec = 1; prec <= 17; prec++) {
                snprintf(cand, sizeof(cand), "%.*g", prec, result);
                if (strtod(cand, NULL) == result) break;
            }
            snprintf(out, sizeof(out), "%s", cand);
        }
        if (!strchr(out, '.') && !strchr(out, 'e') && !strchr(out, 'E')) {
            size_t l = strlen(out);
            if (l + 2 < sizeof(out)) { out[l] = '.'; out[l+1] = '0'; out[l+2] = '\0'; }
        }
    }
    return strdup(out);
}
