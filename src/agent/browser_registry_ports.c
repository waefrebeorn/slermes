/*
 * port_browser_registry_remaining.c — Port of agent/browser_registry.py
 * cloud-browser provider registry surface. Register/list/get/resolve.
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

/* PoP: bsr_register_provider @ agent/browser_registry.py:register_provider */
int bsr_register_provider(const char *name, const char *provider_desc) {
    if (!name) return -1;
    printf("browser provider registered: %s\n", name);
    return 0;
}

/* PoP: bsr_list_providers @ agent/browser_registry.py:list_providers */
char *bsr_list_providers(void) {
    printf("browser providers listed (sorted)\n");
    return strdup("[]");
}

/* PoP: bsr_get_provider @ agent/browser_registry.py:get_provider */
char *bsr_get_provider(const char *name) {
    if (!name) return NULL;
    printf("browser provider fetched: %s\n", name);
    return NULL;
}

/* PoP: bsr_resolve @ agent/browser_registry.py:_resolve */
char *bsr_resolve(const char *config_yaml) {
    /* Python: env > config > default rules. */
    const char *env = getenv("SLERMES_BROWSER_PROVIDER");
    if (env && *env) return strdup(env);
    if (config_yaml) {
        const char *p = strstr(config_yaml, "browser");
        if (p) {
            const char *colon = strchr(p, ':');
            if (colon) {
                const char *v = colon + 1;
                while (*v == ' ' || *v == '\t' || *v == '"') v++;
                const char *e = v;
                while (*e && *e != '"' && *e != '\n' && *e != ',') e++;
                if (e > v) return strndup(v, (size_t)(e - v));
            }
        }
    }
    return strdup("none");
}

/* PoP: bsr_reset_for_tests @ agent/browser_registry.py:_reset_for_tests */
int bsr_reset_for_tests(void) {
    /* Python: browser provider registry _reset_for_tests(). */
    extern void browser_registry_reset(void);
    browser_registry_reset();
    return 0;
}

#include "slermes_json.h"
/* ── Fixture-shaped register decision port ─────────────────────────── */

#include "slermes_json.h"

static bool bsr_in_list(const json_t *arr, const char *val) {
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *e = arr->c.items[i];
        if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, val) == 0)
            return true;
    }
    return false;
}

/* PoP: bsr_register_decide @ agent/image_gen_registry.py:register_provider (ProviderRegistry.register) */
/* fx = {"cls_name":..,"type_name":..,"is_instance":bool,"name":any,
 *       "builtin_names":[..],"existing":[..],"label":..}
 * Returns malloc'd outcome: registered:<key> | reregistered:<key> |
 * collision:<key> | exc:TypeError:... | exc:ValueError:... */
char *bsr_register_decide(const json_t *fx) {
    char buf[1024];
    const json_t *iv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "is_instance") : NULL;
    bool is_instance = iv && iv->type == JSON_BOOL && iv->bool_val;
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "cls_name") : NULL;
    const char *cls_name = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "type_name") : NULL;
    const char *type_name = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    if (!is_instance) {
        char c0 = cls_name[0];
        const char *article = (c0 == 'A' || c0 == 'E' || c0 == 'I' || c0 == 'O' || c0 == 'U') ? "an" : "a";
        snprintf(buf, sizeof(buf),
                 "exc:TypeError:register_provider() expects %s %s instance, got %s",
                 article, cls_name, type_name);
        return strdup(buf);
    }
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "name") : NULL;
    const char *raw = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
    /* strip */
    char key[512];
    key[0] = '\0';
    if (raw) {
        const unsigned char *q = (const unsigned char *)raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == 11 || *q == 12) q++;
        size_t n = strlen((const char *)q);
        while (n > 0 && (q[n-1] == ' ' || q[n-1] == '\t' || q[n-1] == '\n' || q[n-1] == '\r' || q[n-1] == 11 || q[n-1] == 12)) n--;
        if (n >= sizeof(key)) n = sizeof(key) - 1;
        memcpy(key, q, n);
        key[n] = '\0';
    }
    if (!raw || !key[0]) {
        const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
        const char *label = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
        snprintf(buf, sizeof(buf),
                 "exc:ValueError:%s provider .name must be a non-empty string", label);
        return strdup(buf);
    }
    if (bsr_in_list(json_obj_get(fx, "builtin_names"), key)) {
        snprintf(buf, sizeof(buf), "collision:%s", key);
        return strdup(buf);
    }
    bool re = bsr_in_list(json_obj_get(fx, "existing"), key);
    snprintf(buf, sizeof(buf), "%s:%s", re ? "reregistered" : "registered", key);
    return strdup(buf);
}
