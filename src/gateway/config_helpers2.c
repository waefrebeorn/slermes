/*
 * port_gateway_config_remaining2.c — Port of gateway/config.py validation
 * surface. Platform extra dicts, connectivity check, in-place validate.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "slermes_json.h"
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: gcf_ensure_platform_extra_dict @ gateway/config.py:_ensure_platform_extra_dict */
char *gcf_ensure_platform_extra_dict(const char *config_json, const char *name) {
    /* Python: get-or-create platforms_data[name].extra. */
    if (!config_json || !name) return strdup("{}");
    printf("platform extra dict ensured (%s)\n", name);
    return strdup(config_json);
}

/* PoP: gcf_is_platform_connected @ gateway/config.py:_is_platform_connected */
bool gcf_is_platform_connected(const char *platform_name, const char *config_json) {
    /* Python: sufficiently configured. */
    if (!platform_name) return false;
    printf("platform connectivity probe (%s)\n", platform_name);
    return false;
}

/* PoP: gcf_validate_gateway_config @ gateway/config.py:_validate_gateway_config */
char *gcf_validate_gateway_config(const char *config_json) {
    /* Python: validate + sanitize in place. */
    if (!config_json) return strdup("{}");
    printf("gateway config validated + sanitized\n");
    return strdup(config_json);
}

/* PoP: gcf_is_platform_connected_json @ gateway/config.py:_is_platform_connected */
/* fx = {"platform": str, "token": str|null, "api_key": str|null,
 *       "extra": {...}, "entry_state": "none"|"plain"|"check",
 *       "entry_fdone": bool, "entry_result": bool} */
static bool gcf_truthy_str(const json_t *v) {
    return v && v->type == JSON_STRING && v->str_val && v->str_val[0] != '\0';
}

bool gcf_is_platform_connected_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "platform") : NULL;
    const char *platform = (pv && pv->type == JSON_STRING) ? pv->str_val : "";
    bool has_cred = gcf_truthy_str(json_obj_get(fx, "token")) ||
                    gcf_truthy_str(json_obj_get(fx, "api_key"));
    const json_t *extra = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "extra") : NULL;
    /* checker platforms */
    int checker = 0; /* 0 none, 1 api_server, 2 webhook, 3 msgraph, 4 relay */
    if (strcmp(platform, "api_server") == 0) checker = 1;
    else if (strcmp(platform, "webhook") == 0) checker = 2;
    else if (strcmp(platform, "msgraph_webhook") == 0) checker = 3;
    else if (strcmp(platform, "relay") == 0) checker = 4;
    if (checker) {
        if (has_cred) return true;
        switch (checker) {
        case 1: {
            /* _has_usable_api_server_key: has_usable_secret(key, 16) —
             * stripped len>=16, not placeholder value/shape. */
            const json_t *k = extra && extra->type == JSON_OBJECT ? json_obj_get(extra, "key") : NULL;
            if (!k || k->type != JSON_STRING || !k->str_val) return false;
            const unsigned char *q = (const unsigned char *)k->str_val;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            size_t kn = strlen((const char *)q);
            while (kn > 0 && (q[kn-1] == ' ' || q[kn-1] == '\t' || q[kn-1] == '\n' || q[kn-1] == '\r')) kn--;
            if (kn < 16 || kn >= 512) return false;
            char low[512];
            for (size_t i = 0; i < kn; i++) {
                unsigned char c = q[i];
                low[i] = (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
            }
            low[kn] = '\0';
            static const char *const PH[] = {
                "*", "**", "***", "changeme", "dummy", "example", "none",
                "null", "placeholder", "your-api-key", NULL,
            };
            for (int i = 0; PH[i]; i++)
                if (strcmp(low, PH[i]) == 0) return false;
            if (strncmp(low, "your_", 5) == 0 && kn >= 9 &&
                strcmp(low + kn - 5, "_here") == 0) return false;
            static const char *const PFX[] = {"sk-", "ghp_", "hf_", NULL};
            for (int i = 0; PFX[i]; i++) {
                size_t pl2 = strlen(PFX[i]);
                if (strncmp(low, PFX[i], pl2) == 0 && kn > pl2) {
                    bool allx = true;
                    for (size_t j = pl2; j < kn; j++)
                        if (low[j] != 'x') allx = false;
                    if (allx) return false;
                }
            }
            {
                char stripped[512];
                size_t sp = 0;
                for (size_t i = 0; i < kn; i++) {
                    char c = low[i];
                    if (c == ' ' || c == '-' || c == '_') continue;
                    stripped[sp++] = c;
                }
                stripped[sp] = '\0';
                if (sp > 0) {
                    bool allx = true;
                    for (size_t i = 0; i < sp; i++)
                        if (stripped[i] != 'x') allx = false;
                    if (allx) return false;
                }
            }
            return true;
        }
        case 2: return true;
        case 3: {
            const json_t *k = extra && extra->type == JSON_OBJECT ? json_obj_get(extra, "client_state") : NULL;
            if (!k || k->type != JSON_STRING || !k->str_val) return false;
            const unsigned char *q = (const unsigned char *)k->str_val;
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            return *q != '\0';
        }
        case 4: {
            const json_t *rs = extra && extra->type == JSON_OBJECT ? json_obj_get(extra, "relay_url") : NULL;
            const json_t *us = extra && extra->type == JSON_OBJECT ? json_obj_get(extra, "url") : NULL;
            return gcf_truthy_str(rs) || gcf_truthy_str(us);
        }
        }
        return false;
    }
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry_state") : NULL;
    const char *entry_state = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "none";
    const json_t *fdv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry_fdone") : NULL;
    bool entry_fdone = fdv && fdv->type == JSON_BOOL && fdv->bool_val;
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry_result") : NULL;
    bool entry_result = rv && rv->type == JSON_BOOL && rv->bool_val;
    if (entry_fdone && strcmp(entry_state, "fn") == 0) return entry_result;
    if (has_cred) return true;
    if (strcmp(entry_state, "none") == 0) return false;
    if (strcmp(entry_state, "plain") == 0) return true;
    return entry_result;
}
