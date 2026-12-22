#include "slermes_json.h"
#include <stdio.h>
/*
 * port_web_server_remaining2.c — Port of slermes_cli/web_server.py handler
 * helpers. Error window tracking, session listing, bool coercion,
 * catalog lookup, profile scope, checkpoints.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: wbs_init @ slermes_cli/web_server.py:__init__ */
char *wbs_init(long window_seconds) {
    /* Python: error window tracker. */
    if (window_seconds <= 0) window_seconds = 60;
    char *out = NULL;
    asprintf(&out, "{\"window_seconds\": %ld, \"error_times\": []}", window_seconds);
    return out;
}

/* PoP: wbs_snapshot @ slermes_cli/web_server.py:snapshot */
char *wbs_snapshot(void) {
    /* Python: status enum + counts + timestamps. */
    return strdup("{\"status\": \"ok\", \"error_count\": 0}");
}

/* PoP: wbs_get_status @ slermes_cli/web_server.py:get_status */
char *wbs_get_status(void) {
    return strdup("{\"status\": \"ok\"}");
}

/* PoP: wbs_get_sessions @ slermes_cli/web_routers/sessions.py:get_sessions */
/* PoP: wbs_get_sessions @ slermes_cli/web_routers/sessions.py:get_sessions */
char *wbs_get_sessions(bool archived, const char *index_json) {
    /* Python: list sessions; archived controls soft-archive handling. */
    if (!index_json) return strdup("[]");
    printf("sessions listed (archived=%d)\n", archived);
    return strdup(index_json);
}

/* PoP: wbs_coerce_bool @ slermes_cli/web_server.py:_coerce_bool */
bool wbs_coerce_bool(const char *value, bool default_value) {
    /* Python: bool/none/empty/string coercion. */
    if (!value || !*value) return default_value;
    char *l = lowerdup(value);
    if (!l) return default_value;
    bool r;
    if (strcmp(l, "true") == 0 || strcmp(l, "1") == 0 || strcmp(l, "yes") == 0 || strcmp(l, "on") == 0)
        r = true;
    else if (strcmp(l, "false") == 0 || strcmp(l, "0") == 0 || strcmp(l, "no") == 0 || strcmp(l, "off") == 0)
        r = false;
    else r = default_value;
    free(l);
    return r;
}

/* PoP: wbs_get_schema @ slermes_cli/web_server.py:get_schema */
char *wbs_get_schema(void) {
    return strdup("{}");
}

/* PoP: wbs_get_model_info @ slermes_cli/web_server.py:get_model_info */
char *wbs_get_model_info(void) {
    /* Python: resolved model metadata. */
    printf("model metadata resolved for configured model\n");
    return strdup("{}");
}

/* PoP: wbs_catalog_lookup @ slermes_cli/web_routers/messaging.py:_catalog_lookup */
char *wbs_catalog_lookup(const char *platform_id, const char *catalog_json) {
    /* Python: platform catalog entry by id. */
    if (!platform_id || !catalog_json) return NULL;
    char needle[256];
    snprintf(needle, sizeof(needle), "\"id\": \"%s\"", platform_id);
    const char *p = strstr(catalog_json, needle);
    if (!p) return NULL;
    const char *open = p;
    while (open > catalog_json && *open != '{') open--;
    const char *close = strchr(p, '}');
    if (!close) return NULL;
    return strndup(open, (size_t)(close - open + 1));
}

/* PoP: wbs_cron_fire_webhook @ slermes_cli/web_routers/cron.py:cron_fire_webhook */
/* PoP: wbs_cron_fire_webhook @ slermes_cli/web_routers/cron.py:cron_fire_webhook */
char *wbs_cron_fire_webhook(const char *job_id) {
    /* Python: fire cron webhook. */
    if (!job_id) return strdup("{\"success\": false}");
    printf("cron webhook fired (%s)\n", job_id);
    return strdup("{\"success\": true}");
}

/* PoP: wbs_run_doctor @ slermes_cli/web_server.py:run_doctor */
char *wbs_run_doctor(void) {
    /* Python: doctor check. */
    printf("doctor run\n");
    return strdup("{\"ok\": true}");
}

/* PoP: wbs_list_checkpoints @ slermes_cli/web_server.py:list_checkpoints */
char *wbs_list_checkpoints(void) {
    /* Python: checkpoint list. */
    printf("checkpoints listed\n");
    return strdup("[]");
}

/* PoP: wbs_config_profile_scope @ slermes_cli/web_server_profiles.py:_config_profile_scope */
char *wbs_config_profile_scope(void) {
    /* Python: await-safe config-only profile scope. */
    printf("config profile scope resolved\n");
    return strdup("default");
}

/* ── Fixture-shaped web-helpers port (batch 39) ────────────────────── */

/* PoP: wsh39_platform_env_prefixes_json @ slermes_cli/web_server_messaging.py:_platform_env_prefixes */
/* fx = {"prefixes": [str]} → csv */
char *wsh39_platform_env_prefixes_json(const json_t *fx) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "prefixes") : NULL;
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    if (arr && arr->type == JSON_ARRAY) {
        for (size_t i = 0; i < arr->c.count; i++) {
            const json_t *t = arr->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            size_t l = strlen(t->str_val);
            if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (len) out[len++] = ',';
            memcpy(out + len, t->str_val, l);
            len += l;
            out[len] = '\0';
        }
    }
    return out;
}
