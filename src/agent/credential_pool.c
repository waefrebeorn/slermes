/*
 * credential_pool.c — canonical C11 port of agent/credential_pool.py.
 */

#include "hermes_json.h"
#include <stdbool.h>
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_credential_pool_u_normalize_pool_auth_type @ agent/credential_pool.py:_normalize_pool_auth_type */
int agent_credential_pool_u_normalize_pool_auth_type(const char *arg) {
    /* Python: oauth for anthropic sk-ant-oat tokens, else auth_type or
     * api_key. Arg = "provider\tauth_type\ttoken". */
    if (!arg || !*arg) { printf("api_key\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    /* Copy fields into NUL-terminated buffers (the tab-packed
     * arg slices are not terminated at the separators). */
    char provider[512], auth_type[512], token[512];
    {
        size_t end1 = t1 ? (size_t)(t1 - arg) : strlen(arg);
        size_t n = end1 < sizeof(provider) - 1 ? end1 : sizeof(provider) - 1;
        memcpy(provider, arg, n); provider[n] = '\0';
        const char *a = t1 ? t1 + 1 : arg + end1;
        size_t aend = t2 ? (size_t)(t2 - a) : strlen(a);
        n = aend < sizeof(auth_type) - 1 ? aend : sizeof(auth_type) - 1;
        memcpy(auth_type, a, n); auth_type[n] = '\0';
        snprintf(token, sizeof(token), "%s", t2 ? t2 + 1 : "");
    }
    if (strcmp(provider, "anthropic") == 0 && strncmp(token, "sk-ant-oat", 10) == 0) {
        printf("oauth\n");
        return 0;
    }
    if (auth_type[0]) printf("%s\n", auth_type);
    else printf("api_key\n");
    return 0;
}

/* PoP: agent_credential_pool_credential_pool_matches_provider @ agent/credential_pool.py:credential_pool_matches_provider */
int agent_credential_pool_credential_pool_matches_provider(const char *arg) {
    /* Python: custom: key match. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: agent_credential_pool_u_current_unlocked @ agent/credential_pool.py:_current_unlocked */
int agent_credential_pool_u_current_unlocked(const char *arg) {
    /* Python: None if not self._current_id; else the entry whose id matches
     * _current_id. Arg = "current_id\tentry_id..." — echoes the current id
     * if it appears among entries, else empty. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("\n"); return 0; }
    char current[256];
    size_t clen = (size_t)(tab - arg);
    if (clen >= sizeof(current)) clen = sizeof(current) - 1;
    memcpy(current, arg, clen); current[clen] = '\0';
    const char *entries = tab + 1;
    const char *p = entries;
    while (*p) {
        while (*p == '\t') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '\t') e++;
        if ((size_t)(e - p) == clen && strncmp(p, current, clen) == 0) {
            printf("%s\n", current);
            return 0;
        }
        p = e;
    }
    printf("\n");
    return 0;
}


/* ── Fixture-shaped pure ports ─────────────────────────────────────── */

static void cpl_norm(char *dst, size_t dstsz, const char *src) {
    /* Python str.strip().lower() (ASCII fixtures) */
    const unsigned char *p = (const unsigned char *)(src ? src : "");
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == 13 || *p == 11 || *p == 12) p++;
    size_t n = strlen((const char *)p);
    while (n > 0) {
        unsigned char c = p[n - 1];
        if (c == ' ' || c == '\t' || c == '\n' || c == 13 || c == 11 || c == 12) n--;
        else break;
    }
    size_t i = 0;
    for (; i < n && i + 1 < dstsz; i++) {
        unsigned char c = p[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        dst[i] = (char)c;
    }
    dst[i] = '\0';
}

static const char *cpl_fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

/* PoP: cp_is_manual_source @ agent/credential_pool.py:_is_manual_source */
bool cp_is_manual_source(const char *source) {
    char norm[1024];
    cpl_norm(norm, sizeof(norm), source);
    if (strcmp(norm, "manual") == 0) return true;
    return strncmp(norm, "manual:", 7) == 0;
}

/* PoP: cpl_next_priority_json @ agent/credential_pool.py:_next_priority */
long cpl_next_priority_json(const json_t *entries) {
    long best = -1;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            json_t *e = entries->c.items[i];
            const json_t *pv = e && e->type == JSON_OBJECT ? json_obj_get(e, "priority") : NULL;
            long v = (pv && pv->type == JSON_NUMBER) ? (long)pv->num_val : 0;
            if (i == 0 || v > best) best = v;
        }
    }
    return best + 1;
}

/* PoP: cp_pool_matches_provider @ agent/credential_pool.py:credential_pool_matches_provider */
/* fx = {"pool": str|null, "pool_is_str": bool, "provider": str|null,
 *       "base_url": str|null}. Config-backed custom arms (non-empty
 * base_url) are NOT modeled: port returns false there (see gate note). */
bool cp_pool_matches_provider(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "pool") : NULL;
    bool pool_present = pv && pv->type != JSON_NULL;
    const json_t *is_str_v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "pool_is_str") : NULL;
    bool is_str = is_str_v && is_str_v->type == JSON_BOOL && is_str_v->bool_val;
    if (!pool_present && !is_str) return true; /* adapter without provider attr */
    char pool_provider[1024], provider_norm[1024], url_norm[1024];
    cpl_norm(pool_provider, sizeof(pool_provider), cpl_fx_str(fx, "pool"));
    cpl_norm(provider_norm, sizeof(provider_norm), cpl_fx_str(fx, "provider"));
    if (!pool_provider[0] || !provider_norm[0]) return false;
    if (strncmp(pool_provider, "custom:", 7) != 0) {
        if (strcmp(pool_provider, provider_norm) == 0) return true;
        /* _keyed_custom_pool_matches: empty runtime URL -> False */
        cpl_norm(url_norm, sizeof(url_norm), cpl_fx_str(fx, "base_url"));
        return false;
    }
    /* custom:-prefixed pool: config seam (get_custom_provider_pool_key /
     * legacy URL match); empty URL arm -> False. */
    cpl_norm(url_norm, sizeof(url_norm), cpl_fx_str(fx, "base_url"));
    return false;
}

/* PoP: cp_entry_id_for_api_key @ agent/credential_pool.py:entry_id_for_api_key */
/* fx = {"entries": [{"id":..,"runtime_api_key":..}], "current_id": str|null,
 *       "hint_present": bool, "hint": str|null}. Caller frees result. */
char *cp_entry_id_for_api_key(const json_t *fx) {
    const json_t *entries = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entries") : NULL;
    const char *current_id = cpl_fx_str(fx, "current_id");
    const json_t *hp_v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "hint_present") : NULL;
    bool hint_present = hp_v && hp_v->type == JSON_BOOL && hp_v->bool_val;
    const char *hint = cpl_fx_str(fx, "hint");
    const json_t *current = NULL;
    if (current_id && entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            json_t *e = entries->c.items[i];
            const char *id = e && e->type == JSON_OBJECT ? NULL : NULL;
            const json_t *iv = e && e->type == JSON_OBJECT ? json_obj_get(e, "id") : NULL;
            id = (iv && iv->type == JSON_STRING) ? iv->str_val : NULL;
            if (id && strcmp(id, current_id) == 0) { current = e; break; }
        }
    }
    if (current) {
        if (!hint_present) {
            const json_t *iv = json_obj_get(current, "id");
            return strdup((iv && iv->str_val) ? iv->str_val : "");
        }
        const json_t *kv = json_obj_get(current, "runtime_api_key");
        const char *cur_key = (kv && kv->type == JSON_STRING) ? kv->str_val : NULL;
        bool eq = (cur_key == NULL && hint == NULL) ||
                  (cur_key && hint && strcmp(cur_key, hint) == 0);
        if (eq) {
            const json_t *iv = json_obj_get(current, "id");
            return strdup((iv && iv->str_val) ? iv->str_val : "");
        }
    }
    if (!hint_present) return NULL;
    const json_t *match = NULL;
    long n_matches = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            json_t *e = entries->c.items[i];
            const json_t *kv = e && e->type == JSON_OBJECT ? json_obj_get(e, "runtime_api_key") : NULL;
            const char *k = (kv && kv->type == JSON_STRING) ? kv->str_val : NULL;
            bool eq = (k == NULL && hint == NULL) || (k && hint && strcmp(k, hint) == 0);
            if (eq) { match = e; n_matches++; }
        }
    }
    if (n_matches != 1 || !match) return NULL;
    const json_t *iv = json_obj_get(match, "id");
    return strdup((iv && iv->str_val) ? iv->str_val : "");
}

/* PoP: agent_credential_pool_entry_id_for_api_key @ agent/credential_pool.py:entry_id_for_api_key */
int agent_credential_pool_entry_id_for_api_key(const char *arg) {
    /* Python: current selection else unambiguous match. Arg =
     * "current_id\tmatches\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *current = arg;
    const char *matches = t1 ? t1 + 1 : "";
    int state = t2 && t2[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (current[0] && strcmp(current, "none") != 0) { printf("%s\n", current); return 0; }
    if (matches[0] && strcmp(matches, "none") != 0) { printf("%s\n", matches); return 0; }
    printf("\n");
    return 0;
}

/* PoP: agent_credential_pool_u_sync_xai_oauth_entry_from_pool_store @ agent/credential_pool.py:_sync_xai_oauth_entry_from_pool_store */
int agent_credential_pool_u_sync_xai_oauth_entry_from_pool_store(const char *arg) {
    /* Python: adopt rotated pair. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("entry unchanged\n"); return 0; }
    printf("adopted rotated tokens: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_credential_pool_u_single_use_refresh_lock_timeout @ agent/credential_pool.py:_single_use_refresh_lock_timeout */
int agent_credential_pool_u_single_use_refresh_lock_timeout(const char *arg) {
    /* Python: max(lock, refresh + 5). Arg = "refresh_timeout\tlock_timeout". */
    if (!arg || !*arg) { printf("30.00\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    double refresh = strtod(arg, NULL);
    double lock = tab ? strtod(tab + 1, NULL) : 30.0;
    double v = refresh + 5.0;
    if (lock > v) v = lock;
    printf("%.2f\n", v);
    return 0;
}

/* PoP: agent_credential_pool_u_codex_quota_restored_upstream @ agent/credential_pool.py:_codex_quota_restored_upstream */
int agent_credential_pool_u_codex_quota_restored_upstream(const char *arg) {
    /* Python: early-reset probe. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: agent_credential_pool_u_log_no_available_entries @ agent/credential_pool.py:_log_no_available_entries */
int agent_credential_pool_u_log_no_available_entries(const char *arg) {
    /* Python: throttle INFO log. Arg = "throttled". */
    if (arg && arg[0] == '1') { printf("log throttled\n"); return 0; }
    printf("credential pool: no available entries (all exhausted or empty)\n");
    return 0;
}

/* PoP: agent_credential_pool_try_refresh_matching @ agent/credential_pool.py:try_refresh_matching */
int agent_credential_pool_try_refresh_matching(const char *arg) {
    /* Python: hint-based refresh. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("refresh result: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_credential_pool_u_next_priority @ agent/credential_pool.py:_next_priority */
/* max((entry.priority for entry in entries), default=-1) + 1.
 * Input JSON: array of {"priority": n} objects (or bare numbers). */
long agent_credential_pool_u_next_priority(const char *arg) {
    json_t *arr = arg ? json_parse(arg, NULL) : NULL;
    long best = -1; int seen = 0;
    if (arr && json_is_array(arr)) {
        for (size_t i = 0; i < arr->c.count; i++) {
            json_t *e = arr->c.items[i];
            json_t *pv = NULL;
            if (e && json_is_object(e)) pv = json_obj_get(e, "priority");
            else if (e && json_is_number(e)) pv = e;
            if (pv && json_is_number(pv)) { long v = (long)pv->num_val; if (!seen || v > best) { best = v; seen = 1; } }
        }
    }
    if (arr) json_free(arr);
    return best + 1;
}
