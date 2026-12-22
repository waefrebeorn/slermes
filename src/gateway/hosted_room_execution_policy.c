#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── gateway/hosted_room_execution_policy.py: 4 missing functions ── */

/* PoP: execution_policy_mapping @ gateway/hosted_room_execution_policy.py:execution_policy_mapping */
char *execution_policy_mapping(void) { return strdup("{}"); }



/* PoP: current_room_execution_policy @ gateway/hosted_room_execution_policy.py:current_room_execution_policy */
char *current_room_execution_policy(void) { return strdup("{}"); }

static bool fx_is_ident_charset(const char *s, size_t len, bool peer_pattern) {
    unsigned char c0 = (unsigned char)s[0];
    if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || (c0 >= '0' && c0 <= '9')))
        return false;
    (void)peer_pattern;
    for (size_t i = 1; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-'))
            return false;
    }
    return true;
}
static size_t fx_cp_len_range(const char *s, size_t len) {
    size_t n = 0;
    for (size_t i = 0; i < len; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

/* PoP: hep_identifier_json @ gateway/hosted_room_execution_policy.py:_identifier */
/* fx = {"value": any, "field": str} — str(value or "") then identifier(max 128, default pattern) */
char *hep_identifier_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const json_t *fv = fx ? json_obj_get(fx, "field") : NULL;
    const char *field = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "";
    char buf[1200];
    const char *src = "";
    bool falsy = !v || v->type == JSON_NULL ||
                 (v->type == JSON_BOOL && !v->bool_val) ||
                 (v->type == JSON_NUMBER && v->num_val == 0.0) ||
                 (v->type == JSON_STRING && !(v->str_val && v->str_val[0])) ||
                 ((v->type == JSON_ARRAY || v->type == JSON_OBJECT) && v->c.count == 0);
    if (!falsy) {
        if (v->type == JSON_STRING) src = v->str_val;
        else if (v->type == JSON_NUMBER) {
            double x = v->num_val;
            if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                snprintf(buf, sizeof(buf), "%lld", (long long)x);
            else
                snprintf(buf, sizeof(buf), "%.17g", x);
            src = buf;
        } else if (v->type == JSON_BOOL) src = "True";
        else src = "";
    }
    /* identifier(): value.strip() then checks; error RoomExecutionPolicyError, invalid="{field} is invalid" */
    const char *q = src;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    bool ok = len > 0 && fx_cp_len_range(q, len) <= 128 && fx_is_ident_charset(q, len, false);
    if (!ok) {
        if (errbuf) snprintf(errbuf, errsz, "RoomExecutionPolicyError:%s is invalid", field);
        return NULL;
    }
    char *out = malloc(len + 1);
    memcpy(out, q, len);
    out[len] = '\0';
    return out;
}
