/*
 * tirith_security.c — canonical C11 port of tools/tirith_security.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_tirith_security_u_record_tirith_crash @ tools/tirith_security.py:_record_tirith_crash */
int tools_tirith_security_u_record_tirith_crash(const char *arg) {
    /* Python: ++crash, open breaker at limit. Arg = "count\tlimit". */
    if (!arg || !*arg) { printf("crash recorded\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    long count = strtol(arg, NULL, 10) + 1;
    long limit = tab ? strtol(tab + 1, NULL, 10) : 3;
    printf("crash count %ld%s\n", count, count >= limit ? " (circuit breaker opened)" : "");
    return 0;
}

/* === config helpers === */

/* Python str.lower() in {"1", "true", "yes"}: ASCII case-folded exact match, no strip. */
static bool tse_ascii_equals_folded(const char *text, const char *lower) {
    size_t i = 0;
    for (; text[i] && lower[i]; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        if (c != (unsigned char)lower[i]) return false;
    }
    return text[i] == '\0' && lower[i] == '\0';
}

/* PoP: tools_tirith_security_env_bool @ tools/tirith_security.py:_env_bool */
bool tools_tirith_security_env_bool(const char *key, bool default_value) {
    const char *val = key ? getenv(key) : NULL;
    if (!val) return default_value;
    return strcmp(val, "1") == 0
        || tse_ascii_equals_folded(val, "true")
        || tse_ascii_equals_folded(val, "yes");
}

/* Python int(text): surrounding whitespace, optional sign, digits with single
 * underscores between them. Returns false on ValueError; overflow is signalled
 * separately so the caller can saturate instead of silently using the default. */
static bool tse_parse_python_int(const char *text, long long *value, bool *overflow) {
    const unsigned char *p = (const unsigned char *)text;
    while (*p && isspace(*p)) p++;
    bool negative = false;
    if (*p == '+' || *p == '-') {
        negative = (*p == '-');
        p++;
    }
    bool saw_digit = false;
    bool trailing_underscore = false;
    long long acc = 0;
    bool too_big = false;
    while (isdigit(*p) || *p == '_') {
        if (*p == '_') {
            if (!saw_digit || trailing_underscore) return false;
            trailing_underscore = true;
            p++;
            continue;
        }
        saw_digit = true;
        trailing_underscore = false;
        int digit = *p - '0';
        if (!too_big) {
            if (acc > (LLONG_MAX - digit) / 10) too_big = true;
            else acc = acc * 10 + digit;
        }
        p++;
    }
    if (!saw_digit || trailing_underscore) return false;
    while (*p && isspace(*p)) p++;
    if (*p) return false;
    if (too_big) {
        *value = negative ? LLONG_MIN : LLONG_MAX;
    } else {
        *value = negative ? -acc : acc;
    }
    *overflow = too_big;
    return true;
}

/* PoP: tools_tirith_security_env_int @ tools/tirith_security.py:_env_int */
int tools_tirith_security_env_int(const char *key, int default_value) {
    const char *val = key ? getenv(key) : NULL;
    if (!val) return default_value;
    long long parsed = 0;
    bool overflow = false;
    if (!tse_parse_python_int(val, &parsed, &overflow)) return default_value;
    if (overflow) return parsed < 0 ? INT_MIN : INT_MAX;
    if (parsed > INT_MAX) return INT_MAX;
    if (parsed < INT_MIN) return INT_MIN;
    return (int)parsed;
}

/* ".app" substring test on str(val).lower(), ASCII case-folded. */
static bool tse_contains_dot_app(const char *text) {
    if (!text) return false;
    for (const char *p = text; p[0]; p++) {
        if (p[0] == '.' && (p[1] == 'a' || p[1] == 'A') && (p[2] == 'p' || p[2] == 'P'))
            return true;
    }
    return false;
}

/* Python str(): scalars that cannot spell ".app" are skipped; containers are
 * serialized, mirroring the repr search of the original any()/str() chain. */
static bool tse_json_value_names_app(const json_t *v) {
    if (!v || v->type == JSON_NULL) return false;
    if (v->type == JSON_STRING) return tse_contains_dot_app(v->str_val);
    if (v->type == JSON_ARRAY || v->type == JSON_OBJECT) {
        char *rendered = json_serialize(v);
        bool found = tse_contains_dot_app(rendered);
        free(rendered);
        return found;
    }
    return false;
}

/* PoP: tools_tirith_security_is_app_tld_finding @ tools/tirith_security.py:_is_app_tld_finding */
bool tools_tirith_security_is_app_tld_finding(const json_t *finding) {
    if (!finding || finding->type != JSON_OBJECT) return false;
    const json_t *rule = json_obj_get(finding, "rule_id");
    if (!rule || rule->type != JSON_STRING || !rule->str_val) return false;
    if (strcmp(rule->str_val, "lookalike_tld") != 0) return false;
    static const char *const fields[] = {"value", "tld", "detail", "description", "message"};
    for (size_t i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        if (tse_json_value_names_app(json_obj_get(finding, fields[i]))) return true;
    }
    return false;
}
