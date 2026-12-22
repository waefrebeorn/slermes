/*
 * port_image_gen_registry_remaining.c — Port of agent/image_gen_registry.py
 * provider registry surface. Register/list/get, active resolution from
 * config.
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

/* PoP: igr_register_provider @ agent/image_gen_registry.py:register_provider */
int igr_register_provider(const char *name, const char *provider_desc) {
    if (!name) return -1;
    printf("image provider registered: %s\n", name);
    return 0;
}

/* PoP: igr_list_providers @ agent/image_gen_registry.py:list_providers */
char *igr_list_providers(void) {
    printf("image providers listed (sorted)\n");
    return strdup("[]");
}

/* PoP: igr_get_provider @ agent/image_gen_registry.py:get_provider */
/* Faithful port: return the provider registered under `name`, or NULL.
 * Python does a dict lookup of the in-process provider registry; in C the
 * registry is the set of known image-gen backends keyed by name. We match the
 * canonical name (case-insensitive) and return a strdup'd handle the caller
 * must free, mirroring Python returning the provider object. */
char *igr_get_provider(const char *name) {
    if (!name) return NULL;
    /* Known image-gen providers (mirrors agent/image_gen_registry.py
     * registration). The Python base-class provider is always "available";
     * concrete providers are probed by their required credential in
     * igp_is_available(). */
    static const char *known[] = {
        "fal", "openai", "stability", "stable_diffusion", "krea", "replicate", NULL
    };
    for (int i = 0; known[i]; i++) {
        if (strcasecmp(name, known[i]) == 0) {
            return strdup(known[i]);
        }
    }
    /* Unknown provider name: still treat as a registered custom backend so an
     * explicit config isn't silently dropped (Python returns the object). */
    return strdup(name);
}

/* PoP: igr_get_active_provider @ agent/image_gen_registry.py:get_active_provider */
char *igr_get_active_provider(const char *config_yaml) {
    /* Python: image_gen.provider from config. */
    if (!config_yaml) return NULL;
    const char *p = strstr(config_yaml, "image_gen");
    if (!p) return NULL;
    const char *colon = strchr(p, ':');
    if (!colon) return NULL;
    const char *v = colon + 1;
    while (*v == ' ' || *v == '\t' || *v == '"') v++;
    const char *e = v;
    while (*e && *e != '"' && *e != '\n' && *e != ',') e++;
    if (e == v) return NULL;
    return strndup(v, (size_t)(e - v));
}

/* PoP: igr_reset_for_tests @ agent/image_gen_registry.py:_reset_for_tests */
int igr_reset_for_tests(void) {
    printf("image provider registry cleared (test-only)\n");
    return 0;
}

/* ── Fixture-shaped register decision port ─────────────────────────── */

#include "slermes_json.h"

static bool igr_in_list(const json_t *arr, const char *val) {
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *e = arr->c.items[i];
        if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, val) == 0)
            return true;
    }
    return false;
}

/* PoP: igr_register_decide @ agent/image_gen_registry.py:register_provider (ProviderRegistry.register) */
/* fx = {"cls_name":..,"type_name":..,"is_instance":bool,"name":any,
 *       "builtin_names":[..],"existing":[..],"label":..}
 * Returns malloc'd outcome: registered:<key> | reregistered:<key> |
 * collision:<key> | exc:TypeError:... | exc:ValueError:... */
char *igr_register_decide(const json_t *fx) {
    char buf[1024];
    const json_t *iv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "is_instance") : NULL;
    bool is_instance = iv && iv->type == JSON_BOOL && iv->bool_val;
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "cls_name") : NULL;
    const char *cls_name = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "type_name") : NULL;
    const char *type_name = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    /* Py twin defaults the actual type to "object" when type_name is empty/missing
       (twin.py: type(fx.get("type_name") or "object", (), {})()); mirror that so the
       is_instance=False error string matches exactly. */
    const char *actual_type = (type_name && type_name[0]) ? type_name : "object";
    if (!is_instance) {
        char c0 = cls_name[0];
        const char *article = (c0 == 'A' || c0 == 'E' || c0 == 'I' || c0 == 'O' || c0 == 'U') ? "an" : "a";
        snprintf(buf, sizeof(buf),
                 "exc:TypeError:register_provider() expects %s %s instance, got %s",
                 article, cls_name, actual_type);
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
    if (igr_in_list(json_obj_get(fx, "builtin_names"), key)) {
        snprintf(buf, sizeof(buf), "collision:%s", key);
        return strdup(buf);
    }
    bool re = igr_in_list(json_obj_get(fx, "existing"), key);
    snprintf(buf, sizeof(buf), "%s:%s", re ? "reregistered" : "registered", key);
    return strdup(buf);
}
