#include "hermes_json.h"
#include <stdio.h>
/*
 * port_nous_account_remaining.c — Port of hermes_cli/nous_account.py
 * coercion surface. Strict bool/int/float coercion.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: nac_coerce_bool @ hermes_cli/nous_account.py:_coerce_bool */
bool nac_coerce_bool(const char *value) {
    /* Python: bool only; else None. */
    if (!value) return false;
    return strcmp(value, "true") == 0;
}

/* PoP: nac_coerce_int @ hermes_cli/nous_account.py:_coerce_int */
long nac_coerce_int(const char *value) {
    /* Python: strict int, no bool. */
    if (!value) return -1;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value || *end != '\0') return -1;
    return v;
}

/* PoP: nac_coerce_float @ hermes_cli/nous_account.py:_coerce_float */
double nac_coerce_float(const char *value) {
    /* Python: strict float, no bool. */
    if (!value) return -1.0;
    char *end = NULL;
    double v = strtod(value, &end);
    if (end == value || *end != '\0') return -1.0;
    return v;
}

/* PoP: na_coerce_bool_json @ hermes_cli/nous_account.py:_coerce_bool */
/* fx = {"value": any} → "true"/"false"/"null" */
char *na_coerce_bool_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_BOOL) return strdup("null");
    return strdup(v->bool_val ? "true" : "false");
}

/* ── Fixture-shaped nous-account ports (batch 34) ──────────────────── */

/* PoP: na34_is_paid_json @ hermes_cli/nous_account.py:NousAccountState.is_paid */
/* fx = {"paid_service_access": bool|null} */
bool na34_is_paid_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "paid_service_access") : NULL;
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* PoP: na34_policy_present_json @ hermes_cli/nous_account.py:nous_policy_present */
/* fx = {"access_token": str|null, "claims": {...}|null, "raises": bool}
 * → "true"/"false"/"null" */
char *na34_policy_present_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("null");
    const json_t *tv = fx ? json_obj_get(fx, "access_token") : NULL;
    bool nonblank = tv && tv->type == JSON_STRING && tv->str_val && tv->str_val[0];
    if (nonblank) {
        const char *q = tv->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        if (!*q) nonblank = false;
    }
    if (!nonblank) return strdup("null");
    const json_t *claims = fx ? json_obj_get(fx, "claims") : NULL;
    if (!claims || claims->type != JSON_OBJECT) return strdup("null");
    const json_t *pp = json_obj_get(claims, "policy_present");
    /* _coerce_bool: value if bool else None */
    if (pp && pp->type == JSON_BOOL) return strdup(pp->bool_val ? "true" : "false");
    return strdup("null");
}

/* PoP: na34_policy_notice_json @ hermes_cli/nous_account.py:nous_policy_notice */
/* fx = {"removed": bool, "present": bool|null} */
char *na34_policy_notice_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "removed") : NULL;
    const json_t *pv = fx ? json_obj_get(fx, "present") : NULL;
    bool removed = rv && rv->type == JSON_BOOL && rv->bool_val;
    bool present = pv && pv->type == JSON_BOOL && pv->bool_val;
    if (!removed || !present) return strdup("");
    return strdup("Your organization restricts which models are available \xe2\x80\x94 "
                   "models outside its policy are not listed.");
}
