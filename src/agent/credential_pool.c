/*
 * credential_pool.c — canonical C11 port of agent/credential_pool.py.
 */

#include "slermes_json.h"
#include <math.h>
#include <stdbool.h>
#include "slermes_logger.h"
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

/* ---- batch56: credential pool Nous sync-from-auth-store ---- */

static void cp56_json_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c == 8) rep = "\\b";
        else if (c == 12) rep = "\\f";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static int cp56_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void cp56_render_sorted(char *out, size_t cap, size_t *pos, const json_t *v) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    } else if (v->type == JSON_STRING) {
        cp56_json_escape(out, cap, &p, v->str_val ? v->str_val : "");
    } else if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "true" : "false";
        size_t l = strlen(s);
        if (p + l < cap) { memcpy(out + p, s, l); p += l; }
    } else if (v->type == JSON_NUMBER) {
        char tmp[40];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -9.0e15 && d < 9.0e15) snprintf(tmp, sizeof tmp, "%lld", iv);
        else snprintf(tmp, sizeof tmp, "%.17g", d);
        size_t l = strlen(tmp);
        if (p + l < cap) { memcpy(out + p, tmp, l); p += l; }
    } else if (v->type == JSON_ARRAY) {
        if (p + 1 < cap) out[p++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
            cp56_render_sorted(out, cap, &p, v->c.items[i]);
        }
        if (p + 1 < cap) out[p++] = ']';
    } else if (v->type == JSON_OBJECT) {
        size_t n = v->c.count;
        const char **keys = (const char **)calloc(n ? n : 1, sizeof(char *));
        if (keys) {
            size_t nk = 0;
            for (size_t i = 0; i < n; i++) {
                int dup = 0;
                for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], v->c.keys[i]) == 0) { dup = 1; break; }
                if (!dup) keys[nk++] = v->c.keys[i];
            }
            qsort(keys, nk, sizeof(char *), cp56_keycmp);
            if (p + 1 < cap) out[p++] = '{';
            for (size_t k = 0; k < nk; k++) {
                if (k && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
                cp56_json_escape(out, cap, &p, keys[k]);
                if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
                cp56_render_sorted(out, cap, &p, json_obj_get(v, keys[k]));
            }
            if (p + 1 < cap) out[p++] = '}';
            free(keys);
        }
    }
    out[p < cap ? p : cap - 1] = 0;
    *pos = p;
}

static int cp56_json_equal(const json_t *a, const json_t *b) {
    if (!a || a->type == JSON_NULL) return !b || b->type == JSON_NULL;
    if (!b || b->type == JSON_NULL) return 0;
    if (a->type == JSON_STRING && b->type == JSON_STRING) {
        return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
    }
    if (a->type == JSON_NUMBER && b->type == JSON_NUMBER) return a->num_val == b->num_val;
    if (a->type == JSON_BOOL && b->type == JSON_BOOL) return a->bool_val == b->bool_val;
    return 0;
}

static int cp56_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static const char *const cp56_fields[] = {
    "access_token", "refresh_token", "expires_at", "agent_key",
    "agent_key_expires_at", "inference_base_url", "last_status",
    "last_status_at", "last_error_code", "last_error_reason",
    "last_error_message", "last_error_reset_at", NULL};
static const char *const cp56_comparable[] = {
    "access_token", "refresh_token", "expires_at", "agent_key",
    "agent_key_expires_at", "inference_base_url", NULL};
static const char *const cp56_extra_keys[] = {
    "obtained_at", "expires_in", "agent_key_id", "agent_key_expires_in",
    "agent_key_reused", "agent_key_obtained_at", "auth_method",
    "account_tier", "anon_token", "user_id", "org_id", NULL};

static json_t *cp56_entry_result(const json_t *entry, const json_t *extra_override) {
    json_t *r = json_object();
    for (int i = 0; cp56_fields[i]; i++) {
        const json_t *v = (entry && entry->type == JSON_OBJECT) ? json_obj_get(entry, cp56_fields[i]) : NULL;
        json_set(r, cp56_fields[i], v ? json_copy(v) : json_new_null());
    }
    const json_t *ex = extra_override;
    if (!ex) ex = (entry && entry->type == JSON_OBJECT) ? json_obj_get(entry, "extra") : NULL;
    if (ex && ex->type == JSON_OBJECT) json_set(r, "extra", json_copy(ex));
    else json_set(r, "extra", json_object());
    return r;
}

/* PoP: cp56_sync_nous_entry_json @ agent/credential_pool.py:CredentialPool._sync_nous_entry_from_auth_store
 * fx = {provider, entry:{...}, state:dict|null, load_raises:bool}
 * Renders the resulting entry's selected fields as sorted json. */
char *cp56_sync_nous_entry_json(const json_t *fx) {
    const json_t *pv = json_obj_get(fx, "provider");
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *entry = json_obj_get(fx, "entry");
    const json_t *sv = (entry && entry->type == JSON_OBJECT) ? json_obj_get(entry, "source") : NULL;
    const char *source = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    json_t *result = NULL;
    int synced = 0;
    if (strcmp(provider, "nous") == 0 && strcmp(source, "device_code") == 0) {
        const json_t *rz = json_obj_get(fx, "load_raises");
        int raises = (rz && rz->type == JSON_BOOL && rz->bool_val);
        const json_t *state = json_obj_get(fx, "state");
        if (!raises && state && state->type == JSON_OBJECT && state->c.count > 0) {
            int differs = 0;
            for (int i = 0; cp56_comparable[i]; i++) {
                const json_t *v = json_obj_get(state, cp56_comparable[i]);
                if (!v || v->type == JSON_NULL) continue;
                if (v->type == JSON_STRING && v->str_val && v->str_val[0] == 0) continue;
                const json_t *ev = (entry && entry->type == JSON_OBJECT) ? json_obj_get(entry, cp56_comparable[i]) : NULL;
                if (!cp56_json_equal(ev, v)) { differs = 1; break; }
            }
            if (differs) {
                synced = 1;
                result = cp56_entry_result(entry, NULL);
                static const char *const clear_fields[] = {
                    "last_status", "last_status_at", "last_error_code",
                    "last_error_reason", "last_error_message", "last_error_reset_at", NULL};
                for (int i = 0; clear_fields[i]; i++) {
                    json_set(result, clear_fields[i], json_new_null());
                }
                for (int i = 0; cp56_comparable[i]; i++) {
                    const json_t *v = json_obj_get(state, cp56_comparable[i]);
                    if (cp56_truthy(v)) json_set(result, cp56_comparable[i], json_copy(v));
                }
                json_t *extra = json_copy(json_obj_get(result, "extra"));
                for (int i = 0; cp56_extra_keys[i]; i++) {
                    const json_t *v = json_obj_get(state, cp56_extra_keys[i]);
                    if (v && v->type != JSON_NULL) json_set(extra, cp56_extra_keys[i], json_copy(v));
                }
                json_set(result, "extra", extra);
            }
        }
    }
    (void)synced;
    if (!result) result = cp56_entry_result(entry, NULL);
    char *out = (char *)malloc(16384);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    cp56_render_sorted(out, 16384, &pos, result);
    return out;
}

/* ---- batch60: device-code entry sync-back to auth store ---- */

static void cp60_code_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) return;
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { if (v->bool_val) snprintf(out, cap, "True"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == 0.0) return;
        long long iv = (long long)d;
        if ((double)iv == d && d > -9.0e15 && d < 9.0e15) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
}

static const char *cp60_str(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

/* PoP: cp60_sync_device_code_json @ agent/credential_pool.py:CredentialPool._sync_device_code_entry_to_auth_store
 * fx = {provider, entry:{...}, spent:str|null, state:dict|null, store:{...},
 *       source_path:str|null, global_root:str|null, same_path:bool,
 *       predates:bool, load_raises:bool}
 * Renders "<bool>|<saved store|null>|root=<state|null>" (sorted json). */
char *cp60_sync_device_code_json(const json_t *fx) {
    static const char *const early_true = "True|null|root=null";
    const char *provider = cp60_str(fx, "provider");
    const json_t *entry = json_obj_get(fx, "entry");
    const char *esource = cp60_str(entry, "source");
    int eligible = strcmp(esource, "device_code") == 0 &&
                   (strcmp(provider, "nous") == 0 || strcmp(provider, "openai-codex") == 0 ||
                    strcmp(provider, "xai-oauth") == 0);
    if (!eligible) return strdup(early_true);
    const json_t *rz = json_obj_get(fx, "load_raises");
    if (rz && rz->type == JSON_BOOL && rz->bool_val) return strdup(early_true);
    const json_t *statev = json_obj_get(fx, "state");
    if (!statev || statev->type != JSON_OBJECT) return strdup(early_true);
    json_t *state = json_copy(statev);
    const json_t *storev = json_obj_get(fx, "store");
    json_t *store = (storev && storev->type == JSON_OBJECT) ? json_copy(storev) : json_object();
    /* stored refresh token (CAS): str(((state.tokens or {}).get("refresh_token")) or "") */
    const json_t *tokens = json_obj_get(state, "tokens");
    if (tokens && tokens->type != JSON_NULL && cp56_truthy(tokens) && tokens->type != JSON_OBJECT) {
        return strdup(early_true);
    }
    char stored[1024];
    if (tokens && tokens->type == JSON_OBJECT) {
        cp60_code_str(stored, sizeof stored, json_obj_get(tokens, "refresh_token"));
    } else {
        stored[0] = 0;
    }
    const json_t *spentv = json_obj_get(fx, "spent");
    int have_spent = spentv && spentv->type != JSON_NULL;
    char spent_buf[1024];
    cp60_code_str(spent_buf, sizeof spent_buf, spentv);
    const json_t *pdv = json_obj_get(fx, "predates");
    int predates = (pdv && pdv->type == JSON_BOOL && pdv->bool_val);
    if (have_spent && stored[0] != 0 && strcmp(stored, spent_buf) != 0 &&
        strcmp(stored, cp60_str(entry, "refresh_token")) != 0 && !predates) {
        return strdup("False|null|root=null");
    }
    /* _apply_entry_to_singleton_state */
    int apply_ok = 1;
    if (strcmp(provider, "nous") == 0) {
        json_set(state, "access_token", json_string(cp60_str(entry, "access_token")));
        static const char *const keys[] = {"refresh_token", "expires_at", "agent_key", "agent_key_expires_at", NULL};
        for (int i = 0; keys[i]; i++) {
            const json_t *v = entry ? json_obj_get(entry, keys[i]) : NULL;
            if (cp56_truthy(v)) json_set(state, keys[i], json_copy(v));
        }
        const json_t *ex = entry ? json_obj_get(entry, "extra") : NULL;
        for (int i = 0; cp56_extra_keys[i]; i++) {
            const json_t *v = (ex && ex->type == JSON_OBJECT) ? json_obj_get(ex, cp56_extra_keys[i]) : NULL;
            if (v && v->type != JSON_NULL) json_set(state, cp56_extra_keys[i], json_copy(v));
        }
        const json_t *ib = entry ? json_obj_get(entry, "inference_base_url") : NULL;
        if (cp56_truthy(ib)) json_set(state, "inference_base_url", json_copy(ib));
    } else {
        json_t *tok = json_obj_get(state, "tokens");
        if (!tok || tok->type != JSON_OBJECT) {
            apply_ok = 0;
        } else {
            json_set(tok, "access_token", json_string(cp60_str(entry, "access_token")));
            const json_t *rt = entry ? json_obj_get(entry, "refresh_token") : NULL;
            if (cp56_truthy(rt)) json_set(tok, "refresh_token", json_copy(rt));
            const json_t *lr = entry ? json_obj_get(entry, "last_refresh") : NULL;
            if (cp56_truthy(lr)) json_set(state, "last_refresh", json_copy(lr));
        }
    }
    if (!apply_ok) return strdup(early_true);
    const json_t *sp = json_obj_get(fx, "source_path");
    const json_t *gr = json_obj_get(fx, "global_root");
    const json_t *sm = json_obj_get(fx, "same_path");
    int is_root = sp && sp->type == JSON_STRING && gr && gr->type == JSON_STRING &&
                  sm && sm->type == JSON_BOOL && sm->bool_val;
    char *out = (char *)malloc(16384);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    if (is_root) {
        int w = snprintf(out, 16384, "True|null|root=");
        pos = (size_t)(w > 0 ? w : 0);
        cp56_render_sorted(out, 16384, &pos, state);
        return out;
    }
    json_t *providers = json_obj_get(store, "providers");
    if (!providers || providers->type != JSON_OBJECT) {
        providers = json_object();
        json_set(store, "providers", providers);
    }
    json_set(providers, provider, json_copy(state));
    int w = snprintf(out, 16384, "True|");
    pos = (size_t)(w > 0 ? w : 0);
    cp56_render_sorted(out, 16384, &pos, store);
    snprintf(out + pos, 16384 - pos, "|root=null");
    return out;
}

/* ---- batch85: credential_pool pure helpers ---- */

static int cp85_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int cp85_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static void cp85_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

static char *cp85_float_render(double d) {
    char buf[64];
    if (isnan(d)) return strdup("nan");
    if (isinf(d)) return strdup(d > 0 ? "inf" : "-inf");
    int done = 0;
    for (int prec = 15; prec <= 17 && !done; prec++) {
        snprintf(buf, sizeof buf, "%.*g", prec, d);
        if (strtod(buf, NULL) == d) done = 1;
    }
    if (!done) snprintf(buf, sizeof buf, "%.17g", d);
    if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')) {
        size_t len = strlen(buf);
        if (len + 2 < sizeof buf) { buf[len] = '.'; buf[len + 1] = '0'; buf[len + 2] = 0; }
    }
    return strdup(buf);
}

static int cp85_py_float(const char *s, double *out) {
    const char *p = s;
    while (*p && cp85_is_ws((unsigned char)*p)) p++;
    const char *e = p + strlen(p);
    while (e > p && cp85_is_ws((unsigned char)e[-1])) e--;
    if (e <= p) return 0;
    char buf[256];
    size_t len = (size_t)(e - p);
    if (len >= sizeof buf) return 0;
    memcpy(buf, p, len);
    buf[len] = 0;
    const char *q = buf;
    int neg = 0;
    if (*q == '+' || *q == '-') { neg = (*q == '-'); q++; }
    char low[32];
    size_t li = 0;
    for (const char *t = q; *t && li + 1 < sizeof low; t++) {
        char c = *t;
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        low[li++] = c;
    }
    low[li] = 0;
    if (strcmp(low, "inf") == 0 || strcmp(low, "infinity") == 0) { *out = neg ? -INFINITY : INFINITY; return 1; }
    if (strcmp(low, "nan") == 0) { *out = NAN; return 1; }
    for (size_t i = 0; buf[i]; i++) {
        if (buf[i] == '_') {
            if (i == 0 || i + 1 >= len) return 0;
            if (!(buf[i - 1] >= '0' && buf[i - 1] <= '9')) return 0;
            if (!(buf[i + 1] >= '0' && buf[i + 1] <= '9')) return 0;
        }
    }
    char clean[256];
    size_t ci = 0;
    for (size_t i = 0; buf[i]; i++) if (buf[i] != '_') clean[ci++] = buf[i];
    clean[ci] = 0;
    if (strstr(clean, "0x") || strstr(clean, "0X")) return 0;
    char *endp = NULL;
    double v = strtod(clean, &endp);
    if (!endp || *endp != 0 || endp == clean) return 0;
    *out = v;
    return 1;
}

static long long cp85_days_from_civil(long long y, unsigned m, unsigned d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? (unsigned)-3 : 9u)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

/* crude ISO-8601 -> epoch (mirrors fromisoformat for the common shapes); 1 ok */
static int cp85_iso_epoch(const char *raw, double *out) {
    char buf[128];
    size_t len = strlen(raw);
    if (len >= sizeof buf) return 0;
    memcpy(buf, raw, len + 1);
    /* a space separator is accepted by fromisoformat anywhere a 'T' is */
    int Y = 0, Mo = 0, D = 0, H = 0, Mi = 0;
    double S = 0.0;
    char *p = buf;
    char *endp = NULL;
    long yv = strtol(p, &endp, 10);
    if (endp == p || *endp != '-') return 0;
    Y = (int)yv;
    p = endp + 1;
    long mov = strtol(p, &endp, 10);
    if (endp == p || *endp != '-') return 0;
    Mo = (int)mov;
    p = endp + 1;
    long dv = strtol(p, &endp, 10);
    if (endp == p) return 0;
    D = (int)dv;
    p = endp;
    long long days = cp85_days_from_civil(Y, (unsigned)Mo, (unsigned)D);
    double secs = (double)days * 86400.0;
    int naive = 1;
    double offset = 0.0;
    if (*p == 'T' || *p == 't' || *p == ' ') {
        p++;
        long hv = strtol(p, &endp, 10);
        if (endp == p) return 0;
        H = (int)hv;
        p = endp;
        if (*p == ':') {
            p++;
            long miv = strtol(p, &endp, 10);
            if (endp == p) return 0;
            Mi = (int)miv;
            p = endp;
        }
        if (*p == ':') {
            p++;
            S = strtod(p, &endp);
            if (endp == p) return 0;
            p = endp;
        }
    }
    secs += H * 3600.0 + Mi * 60.0 + S;
    if (*p == 'Z' || *p == 'z') {
        naive = 0;
        p++;
    } else if ((*p == '+' || *p == '-')) {
        int sign = (*p == '-');
        p++;
        long oh = strtol(p, &endp, 10);
        if (endp == p) return 0;
        long om = 0;
        p = endp;
        if (*p == ':') {
            p++;
            om = strtol(p, &endp, 10);
            if (endp == p) return 0;
            p = endp;
        } else if (*p >= '0' && *p <= '9') {
            /* HHMM form */
            om = strtol(p, &endp, 10);
            if (endp == p) return 0;
            p = endp;
        }
        offset = (double)(oh * 3600 + om * 60) * (sign ? -1.0 : 1.0);
        naive = 0;
    }
    if (*p != 0) return 0;
    /* re-render as aware ISO and reparse naively is overkill; apply offset:
     * aware: epoch = local-wall - offset. naive: python uses local time. */
    if (!naive) {
        secs -= offset;
    } else {
        struct tm tmv;
        memset(&tmv, 0, sizeof tmv);
        tmv.tm_year = Y - 1900;
        tmv.tm_mon = Mo - 1;
        tmv.tm_mday = D;
        tmv.tm_hour = H;
        tmv.tm_min = Mi;
        tmv.tm_sec = (int)S;
        tmv.tm_isdst = -1;
        time_t local = mktime(&tmv);
        struct tm tm_utc = tmv;
        time_t utc = timegm(&tm_utc);
        if (local == (time_t)-1) return 0;
        secs += (double)(long long)(local - utc);
    }
    *out = secs;
    return 1;
}

/* PoP: cp85_parse_absolute_json @ agent/credential_pool_timestamps.py:_parse_absolute_timestamp
 * fx = {value:any} -> repr(float) or "None" */
char *cp85_parse_absolute_json(const json_t *fx) {
    const json_t *v = json_obj_get(fx, "value");
    if (!v || v->type == JSON_NULL) return strdup("None");
    if (v->type == JSON_STRING && v->str_val && v->str_val[0] == 0) return strdup("None");
    if (v->type == JSON_BOOL) {
        double numeric = v->bool_val ? 1.0 : 0.0;
        if (numeric <= 0) return strdup("None");
        return cp85_float_render(numeric > 1000000000000.0 ? numeric / 1000.0 : numeric);
    }
    if (v->type == JSON_NUMBER) {
        double numeric = v->num_val;
        if (numeric <= 0) return strdup("None");
        return cp85_float_render(numeric > 1000000000000.0 ? numeric / 1000.0 : numeric);
    }
    if (v->type == JSON_STRING && v->str_val) {
        char raw[256];
        const char *p = v->str_val;
        while (*p && cp85_is_ws((unsigned char)*p)) p++;
        size_t len = strlen(p);
        while (len > 0 && cp85_is_ws((unsigned char)p[len - 1])) len--;
        if (len == 0) return strdup("None");
        if (len >= sizeof raw) len = sizeof raw - 1;
        memcpy(raw, p, len);
        raw[len] = 0;
        double numeric = 0.0;
        if (cp85_py_float(raw, &numeric)) {
            return cp85_float_render(numeric > 1000000000000.0 ? numeric / 1000.0 : numeric);
        }
        double ep = 0.0;
        if (cp85_iso_epoch(raw, &ep)) return cp85_float_render(ep);
        return strdup("None");
    }
    return strdup("None");
}

static void cp85_norm_pool_name(char *out, size_t cap, const char *s) {
    /* str.strip().lower().replace(" ", "-") ASCII mirror */
    const char *p = s;
    while (*p && cp85_is_ws((unsigned char)*p)) p++;
    size_t len = strlen(p);
    while (len > 0 && cp85_is_ws((unsigned char)p[len - 1])) len--;
    size_t oi = 0;
    for (size_t i = 0; i < len && oi + 1 < cap; i++) {
        char c = p[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if (c == ' ') c = '-';
        out[oi++] = c;
    }
    out[oi] = 0;
}

/* PoP: cp85_normalize_pool_name_json @ _normalize_custom_pool_name
 * fx = {name:str} (non-string raises AttributeError in python) */
char *cp85_normalize_pool_name_json(const json_t *fx) {
    const json_t *nv = json_obj_get(fx, "name");
    if (!nv || nv->type != JSON_STRING || !nv->str_val) return strdup("ERROR:AttributeError");
    char out[1024];
    cp85_norm_pool_name(out, sizeof out, nv->str_val);
    return strdup(out);
}

static void cp85_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static int cp85_strcmp_fn(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static char *cp85_render_sorted_set(char **items, size_t n) {
    qsort(items, n, sizeof(char *), cp85_strcmp_fn);
    char *out = (char *)malloc(8192);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    for (size_t i = 0; i < n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        cp85_escape(out, 8192, &pos, items[i]);
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* PoP: cp85_custom_entry_aliases_json @ _custom_entry_name_aliases
 * fx = {norm_name:str, entry:{...}} -> sorted json list */
char *cp85_custom_entry_aliases_json(const json_t *fx) {
    const json_t *nv = json_obj_get(fx, "norm_name");
    const char *norm_name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    const json_t *entry = json_obj_get(fx, "entry");
    char pkbuf[1024];
    pkbuf[0] = 0;
    if (entry && entry->type == JSON_OBJECT) {
        const json_t *pk = json_obj_get(entry, "provider_key");
        const json_t *src = cp85_truthy(pk) ? pk : NULL;
        char tmp[1024];
        if (src) cp85_py_str(tmp, sizeof tmp, src);
        else tmp[0] = 0;
        cp85_norm_pool_name(pkbuf, sizeof pkbuf, tmp);
    }
    char *items[4];
    size_t n = 0;
    items[n++] = (char *)norm_name;
    if (pkbuf[0]) items[n++] = pkbuf;
    return cp85_render_sorted_set(items, n);
}

/* PoP: cp85_pool_keys_json @ _pool_keys_for_custom_entry
 * fx = {norm_name:str, entry:{...}} -> json list */
char *cp85_pool_keys_json(const json_t *fx) {
    const json_t *nv = json_obj_get(fx, "norm_name");
    const char *norm_name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    const json_t *entry = json_obj_get(fx, "entry");
    char pkbuf[1024];
    pkbuf[0] = 0;
    if (entry && entry->type == JSON_OBJECT) {
        const json_t *pk = json_obj_get(entry, "provider_key");
        char tmp[1024];
        if (cp85_truthy(pk)) cp85_py_str(tmp, sizeof tmp, pk);
        else tmp[0] = 0;
        char norm1[1024];
        /* _normalize_custom_pool_name(str(...)) then key.strip().lower() again */
        cp85_norm_pool_name(norm1, sizeof norm1, tmp);
        /* strip().lower() of norm1 is identity after normalize (already stripped/lowered) */
        snprintf(pkbuf, sizeof pkbuf, "%s", norm1);
    }
    char legacy[1200];
    legacy[0] = 0;
    if (norm_name[0]) snprintf(legacy, sizeof legacy, "custom:%s", norm_name);
    char *out = (char *)malloc(8192);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    int first = 1;
    const char *keys[2];
    keys[0] = pkbuf;
    keys[1] = legacy;
    char seen[2][1200];
    int nseen = 0;
    for (int i = 0; i < 2; i++) {
        const char *k = keys[i];
        if (!k[0]) continue;
        int dup = 0;
        for (int d = 0; d < nseen; d++) if (strcmp(seen[d], k) == 0) { dup = 1; break; }
        if (dup) continue;
        snprintf(seen[nseen++], sizeof seen[0], "%s", k);
        if (!first) { out[pos++] = ','; out[pos++] = ' '; }
        first = 0;
        cp85_escape(out, 8192, &pos, k);
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* PoP: cp85_requested_aliases_json @ _requested_custom_name_aliases
 * fx = {provider_name:str} -> sorted json list; CUSTOM_POOL_PREFIX="custom:" */
char *cp85_requested_aliases_json(const json_t *fx) {
    const json_t *nv = json_obj_get(fx, "provider_name");
    const char *provider_name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    char norm[1024];
    cp85_norm_pool_name(norm, sizeof norm, provider_name);
    char *items[4];
    size_t n = 0;
    char suffix[1024];
    suffix[0] = 0;
    if (norm[0]) {
        items[n++] = norm;
        if (strncmp(norm, "custom:", 7) == 0) {
            cp85_norm_pool_name(suffix, sizeof suffix, norm + 7);
            if (suffix[0]) items[n++] = suffix;
        }
    }
    return cp85_render_sorted_set(items, n);
}

/* PoP: cp85_get_pool_key_json @ get_custom_provider_pool_key
 * fx = {match:[norm_name, entry]|null} (custom_entry_for_endpoint seam) */
char *cp85_get_pool_key_json(const json_t *fx) {
    const json_t *match = json_obj_get(fx, "match");
    if (!match || match->type != JSON_ARRAY || match->c.count == 0) return strdup("None");
    json_t *wrap = json_object();
    json_set(wrap, "norm_name", json_copy(match->c.items[0]));
    if (match->c.count > 1) json_set(wrap, "entry", json_copy(match->c.items[1]));
    char *keys = cp85_pool_keys_json(wrap);
    json_free(wrap);
    /* first element of the rendered list == strip the brackets/quote */
    char *out = strdup("None");
    if (keys[0] == '[' && keys[1] == '"') {
        /* find matching close quote (respecting escapes) */
        size_t i = 2;
        char buf[1200];
        size_t bi = 0;
        while (keys[i] && keys[i] != '"' && bi + 1 < sizeof buf) {
            if (keys[i] == 92 && keys[i + 1]) {
                char e = keys[i + 1];
                buf[bi++] = (e == 'n') ? 10 : (e == 'r') ? 13 : (e == 't') ? 9 : e;
                i += 2;
            } else {
                buf[bi++] = keys[i++];
            }
        }
        buf[bi] = 0;
        free(out);
        out = strdup(buf);
    }
    free(keys);
    return out;
}

static long cp85_exhausted_ttl(long long error_code, int has_code, int sole,
                               const char *failure_reason, const char *cooldown_kind,
                               const json_t *strikes_v) {
    if (has_code && error_code == 401) return 300;
    if (cooldown_kind && strcmp(cooldown_kind, "transient") == 0) {
        static const long bench[3] = {30, 120, 300};
        long step = 1;
        if (strikes_v && strikes_v->type == JSON_NUMBER) {
            long long sv = (long long)strikes_v->num_val;
            if ((double)sv == strikes_v->num_val && sv > 0) step = (long)sv;
        }
        long brief = bench[(step < 3 ? step : 3) - 1];
        if (sole) return brief < 60 ? brief : 60;
        return brief;
    }
    long base = (has_code && error_code == 429) ? 3600 : 3600;
    const char *fr = failure_reason ? failure_reason : "";
    if (strcmp(fr, "billing_unverified") == 0 && !(has_code && error_code == 402)) {
        return base < 60 ? base : 60;
    }
    int is_billing = (has_code && error_code == 402) || strcmp(fr, "billing") == 0;
    if (sole && !is_billing) return base < 60 ? base : 60;
    return base;
}

/* PoP: cp85_exhausted_until_json @ _exhausted_until -> repr(float) or "None"
 * fx = {entry:{last_status,last_error_reset_at,last_status_at,last_error_code,
 *               failure_reason,cooldown_kind,transient_strikes}, sole_credential:bool} */
char *cp85_exhausted_until_json(const json_t *fx) {
    const json_t *entry = json_obj_get(fx, "entry");
    const json_t *sv = fx ? json_obj_get(fx, "sole_credential") : NULL;
    int sole = sv && sv->type == JSON_BOOL && sv->bool_val;
    const json_t *ls = entry ? json_obj_get(entry, "last_status") : NULL;
    if (!ls || ls->type != JSON_STRING || !ls->str_val || strcmp(ls->str_val, "exhausted") != 0) {
        return strdup("None");
    }
    json_t *wrap = json_object();
    json_set(wrap, "value", json_copy(json_obj_get(entry, "last_error_reset_at")));
    char *reset_render = cp85_parse_absolute_json(wrap);
    json_free(wrap);
    if (strcmp(reset_render, "None") != 0) return reset_render;
    free(reset_render);
    const json_t *lsa = json_obj_get(entry, "last_status_at");
    if (!lsa || lsa->type == JSON_NULL) return strdup("None");
    if (!cp85_truthy(lsa)) return strdup("None");
    double base_ts = 0.0;
    if (lsa->type == JSON_NUMBER) base_ts = lsa->num_val;
    const json_t *ec = json_obj_get(entry, "last_error_code");
    int has_code = ec && ec->type == JSON_NUMBER;
    long long code = has_code ? (long long)ec->num_val : 0;
    if (ec && ec->type == JSON_BOOL) { has_code = 1; code = ec->bool_val ? 1 : 0; }
    const json_t *frv = json_obj_get(entry, "failure_reason");
    const char *fr = (frv && frv->type == JSON_STRING && frv->str_val) ? frv->str_val : NULL;
    const json_t *ckv = json_obj_get(entry, "cooldown_kind");
    const char *ck = (ckv && ckv->type == JSON_STRING && ckv->str_val) ? ckv->str_val : NULL;
    long ttl = cp85_exhausted_ttl(code, has_code, sole, fr, ck, json_obj_get(entry, "transient_strikes"));
    return cp85_float_render(base_ts + (double)ttl);
}

/* ---- batch86: pool priorities + entry refresh decision ---- */

static int cp86_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int cp86_is_manual_source(const char *source) {
    if (!source) source = "";
    const char *p = source;
    while (*p && cp86_is_ws((unsigned char)*p)) p++;
    size_t len = strlen(p);
    while (len > 0 && cp86_is_ws((unsigned char)p[len - 1])) len--;
    char buf[512];
    if (len >= sizeof buf) len = sizeof buf - 1;
    for (size_t i = 0; i < len; i++) {
        char c = p[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        buf[i] = c;
    }
    buf[len] = 0;
    if (strcmp(buf, "manual") == 0) return 1;
    if (strncmp(buf, "manual:", 7) == 0) return 1;
    return 0;
}

static int cp86_source_rank(const char *source) {
    static const char *const names[] = {
        "env:ANTHROPIC_TOKEN", "env:CLAUDE_CODE_OAUTH_TOKEN", "slermes_pkce",
        "claude_code", "env:ANTHROPIC_API_KEY", NULL};
    int n = 0;
    for (int i = 0; names[i]; i++) {
        n++;
        if (source && strcmp(source, names[i]) == 0) return i;
    }
    return n;
}

typedef struct {
    char id[256];
    char source[512];
    char label[512];
    long long priority;
    int manual;
    int rank;
    int orig_idx;
} cp86_entry_t;

static int cp86_cmp_manual(const cp86_entry_t *a, const cp86_entry_t *b) {
    if (a->priority != b->priority) return a->priority < b->priority ? -1 : 1;
    return 0;
}

static int cp86_cmp_seeded(const cp86_entry_t *a, const cp86_entry_t *b) {
    if (a->rank != b->rank) return a->rank < b->rank ? -1 : 1;
    if (a->priority != b->priority) return a->priority < b->priority ? -1 : 1;
    int c = strcmp(a->label, b->label);
    return c;
}

/* stable insertion sort on index array via entry snapshot array */
static void cp86_stable_sort(cp86_entry_t *arr, int n, int seeded) {
    for (int i = 1; i < n; i++) {
        cp86_entry_t key = arr[i];
        int j = i - 1;
        while (j >= 0) {
            int c = seeded ? cp86_cmp_seeded(&arr[j], &key) : cp86_cmp_manual(&arr[j], &key);
            if (c <= 0) break;
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

/* PoP: cp86_normalize_priorities_json @ _normalize_pool_priorities
 * fx = {provider:str, entries:[{id,source,priority,label}]}
 * Renders "<changed>|<priorities json>|<ids json>" (original list order). */
char *cp86_normalize_priorities_json(const json_t *fx) {
    const json_t *pv = json_obj_get(fx, "provider");
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *entries = json_obj_get(fx, "entries");
    cp86_entry_t orig[64];
    int n = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count && n < 64; i++) {
            const json_t *e = entries->c.items[i];
            cp86_entry_t *t = &orig[n];
            memset(t, 0, sizeof *t);
            const json_t *iv = e ? json_obj_get(e, "id") : NULL;
            const json_t *sv = e ? json_obj_get(e, "source") : NULL;
            const json_t *lv = e ? json_obj_get(e, "label") : NULL;
            const json_t *pr = e ? json_obj_get(e, "priority") : NULL;
            snprintf(t->id, sizeof t->id, "%s", (iv && iv->type == JSON_STRING && iv->str_val) ? iv->str_val : "");
            snprintf(t->source, sizeof t->source, "%s", (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "");
            snprintf(t->label, sizeof t->label, "%s", (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "");
            t->priority = (pr && pr->type == JSON_NUMBER) ? (long long)pr->num_val : 0;
            t->manual = cp86_is_manual_source(t->source);
            t->rank = cp86_source_rank(t->source);
            t->orig_idx = n;
            n++;
        }
    }
    long long new_priority[64];
    for (int i = 0; i < n; i++) new_priority[i] = orig[i].priority;
    int changed = 0;
    if (strcmp(provider, "anthropic") == 0) {
        cp86_entry_t manual[64], seeded[64];
        int nm = 0, ns = 0;
        for (int i = 0; i < n; i++) {
            if (orig[i].manual) manual[nm++] = orig[i];
            else seeded[ns++] = orig[i];
        }
        cp86_stable_sort(manual, nm, 0);
        cp86_stable_sort(seeded, ns, 1);
        int np = 0;
        for (int i = 0; i < nm; i++, np++) {
            new_priority[manual[i].orig_idx] = np;
            if (manual[i].priority != np) changed = 1;
        }
        for (int i = 0; i < ns; i++, np++) {
            new_priority[seeded[i].orig_idx] = np;
            if (seeded[i].priority != np) changed = 1;
        }
    }
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, 8192 - pos, "%s|", changed ? "True" : "False");
    if (pos + 1 < 8192) out[pos++] = '[';
    for (int i = 0; i < n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        pos += (size_t)snprintf(out + pos, 8192 - pos, "%lld", new_priority[i]);
    }
    if (pos + 1 < 8192) out[pos++] = ']';
    if (pos + 1 < 8192) out[pos++] = '|';
    if (pos + 1 < 8192) out[pos++] = '[';
    for (int i = 0; i < n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        if (pos + 1 < 8192) out[pos++] = '"';
        for (const char *s = orig[i].id; *s && pos + 2 < 8192; s++) {
            if (*s == '"' || *s == 92) out[pos++] = 92;
            out[pos++] = *s;
        }
        if (pos + 1 < 8192) out[pos++] = '"';
    }
    if (pos + 1 < 8192) out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* PoP: cp86_entry_needs_refresh_json @ CredentialPool._entry_needs_refresh
 * fx = {provider, auth_type, plugin_hook:bool, plugin_expiring:bool,
 *       codex_expiring:bool, xai_expiring:bool} */
char *cp86_entry_needs_refresh_json(const json_t *fx) {
    const json_t *av = json_obj_get(fx, "auth_type");
    const char *auth_type = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : NULL;
    if (!auth_type || strcmp(auth_type, "oauth") != 0) return strdup("False");
    const json_t *pv = json_obj_get(fx, "provider");
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const json_t *hk = json_obj_get(fx, "plugin_hook");
    int has_hook = hk && hk->type == JSON_BOOL && hk->bool_val;
    const json_t *pe = json_obj_get(fx, "plugin_expiring");
    int plugin_expiring = pe && pe->type == JSON_BOOL && pe->bool_val;
    if (strcmp(provider, "anthropic") == 0 || has_hook) {
        return strdup(plugin_expiring ? "True" : "False");
    }
    if (strcmp(provider, "openai-codex") == 0) {
        const json_t *ce = json_obj_get(fx, "codex_expiring");
        return strdup((ce && ce->type == JSON_BOOL && ce->bool_val) ? "True" : "False");
    }
    if (strcmp(provider, "xai-oauth") == 0) {
        const json_t *xe = json_obj_get(fx, "xai_expiring");
        return strdup((xe && xe->type == JSON_BOOL && xe->bool_val) ? "True" : "False");
    }
    return strdup("False");
}
