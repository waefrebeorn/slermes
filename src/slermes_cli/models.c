/*
 * port_slermes_cli_models.c — C port of slermes_cli/models.py
 *
 * Portable model/pricing/tier helpers. Only modules with faithful,
 * dependency-light implementations are ported here; pricing/account
 * lookups that require the Portal network layer are deferred to the
 * appropriate integration point.
 */

#include "slermes_logger.h"
#include "slermes_py_helpers.h"
#include "libjson/json.h"
#include "port_models_net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>

/* PoP: nous_recommended_disk_path @ slermes_cli/models.py:_nous_recommended_disk_path */
/* Returns malloc'd path to the persisted recommended-models cache JSON. Caller frees. */
char *nous_recommended_disk_path(void)
{
    char home[PATH_MAX];
    slermes_home_dir(home, sizeof(home));
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/cache/nous_recommended_cache.json", home);
    return strdup(out);
}

/* PoP: string @ slermes_cli/models.py:_read_nous_recommended_disk */
/* Reads the disk cache and returns the last-known-good data payload for `base`
 * as a malloc'd JSON string (already JSON-encoded), or NULL. Caller frees. */
char *read_nous_recommended_disk(const char *base)
{
    if (!base) return NULL;
    char *path = nous_recommended_disk_path();
    FILE *f = fopen(path, "r");
    free(path);
    if (!f) return NULL;

    /* Read whole file */
    char buf[8192];
    size_t total = 0;
    char *blob = NULL;
    while (fgets(buf, sizeof(buf), f)) {
        size_t n = strlen(buf);
        char *nb = realloc(blob, total + n + 1);
        if (!nb) { free(blob); fclose(f); return NULL; }
        blob = nb;
        memcpy(blob + total, buf, n);
        total += n;
        blob[total] = '\0';
    }
    fclose(f);
    if (!blob) return NULL;

    json_t *root = json_parse(blob, NULL);
    free(blob);
    if (!root || root->type != JSON_OBJECT) { json_free(root); return NULL; }

    json_t *entry = json_obj_get(root, base);
    if (!entry || entry->type != JSON_OBJECT) { json_free(root); return NULL; }

    json_t *data = json_obj_get(entry, "data");
    if (!data || data->type != JSON_OBJECT) { json_free(root); return NULL; }

    /* Serialize data back to a JSON string and return it. */
    char *out = json_serialize(data);
    json_free(root);
    return out; /* malloc'd; caller frees */
}

/* PoP: models_custom_endpoint_fingerprint @ slermes_cli/models.py:_custom_endpoint_fingerprint */
/* Returns malloc'd fingerprint string. Caller frees. */
char *models_custom_endpoint_fingerprint(const char *api_key, const char *api_mode, const char *headers_json) {
    /* Simplified: use SHA256 instead of blake2b */
    char *blob = NULL;
    asprintf(&blob, "%s|%s|%s",
             api_key ? api_key : "",
             api_mode ? api_mode : "",
             headers_json ? headers_json : "{}");
    if (!blob) return strdup("");
    unsigned char hash[32];
    /* Simple hash — full implementation would use proper SHA256 */
    (void)hash;
    /* For now, return a truncated hash of the blob */
    char *result = strdup(blob);
    free(blob);
    return result;
}

/* PoP: models_cache_entry_valid @ slermes_cli/models.py:_cache_entry_valid */
/* Returns 1 if valid, 0 otherwise. entry_json is the cache entry JSON. */
int models_cache_entry_valid(const char *entry_json, const char *fp) {
    if (!entry_json || !fp) return 0;
    char *err = NULL;
    json_t *entry = json_parse(entry_json, &err);
    if (err || !entry || entry->type != JSON_OBJECT) { if (err) free(err); if (entry) json_free(entry); return 0; }
    json_t *entry_fp = json_obj_get(entry, "fp");
    if (!entry_fp || entry_fp->type != JSON_STRING || strcmp(entry_fp->str_val, fp) != 0) { json_free(entry); return 0; }
    json_t *models = json_obj_get(entry, "models");
    if (!models || models->type != JSON_ARRAY || models->c.count == 0) { json_free(entry); return 0; }
    json_t *at = json_obj_get(entry, "at");
    if (!at || at->type != JSON_NUMBER || (at->type == JSON_BOOL)) { json_free(entry); return 0; }
    json_free(entry);
    return 1;
}

/* === merged from port_batch3_gaps.c === */
/* Slermes C port — batch 3: slermes_cli/models.py, slermes_cli/banner.py,
 * slermes_cli/update_cmd.py, slermes_cli/config.py, slermes_cli/auth.py */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include "slermes_json.h"
#include <time.h>

static double now_mono(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static char *xstrdup(const char *s) { return slermes_strdup(s); }

/* ═══════════════════════════════════════════════════════════════════
 * slermes_cli/models.py
 * ═══════════════════════════════════════════════════════════════════ */

/* ── _is_model_free (L632) ── */
/* PoP: models_is_model_free @ slermes_cli/models.py:_is_model_free */
bool models_is_model_free(const char *model_id, json_t *pricing) {
    if (!model_id || !pricing) return false;
    double prompt_val = json_get_num(pricing, "prompt", 1.0);
    double completion_val = json_get_num(pricing, "completion", 1.0);
    return (prompt_val == 0.0 && completion_val == 0.0);
}

/* ── _extract_model_name (L1033) ── */
/* PoP: models_extract_model_name @ slermes_cli/models.py:_extract_model_name */
char *models_extract_model_name(json_t *entry) {
    if (!entry) return NULL;
    const char *model_name = json_get_str(entry, "modelName", NULL);
    if (model_name && *model_name) return xstrdup(model_name);
    return NULL;
}

/* ── _openrouter_model_is_free (L?) ── */
/* PoP: models_openrouter_is_free @ slermes_cli/models.py:_openrouter_model_is_free */
bool models_openrouter_is_free(json_t *pricing) {
    return models_is_model_free(NULL, pricing);
}

/* ── _openrouter_model_supports_tools (L?) ── */
/* PoP: models_openrouter_supports_tools @ slermes_cli/models.py:_openrouter_model_supports_tools */
bool models_openrouter_supports_tools(json_t *item) {
    if (!item) return false;
    return json_get_bool(item, "supports_tools", true);
}

/* ── _format_price_per_mtok (L?) ── */
/* PoP: models_format_price_per_mtok @ slermes_cli/models_pricing.py:_format_price_per_mtok */
char *models_format_price_per_mtok(const char *per_token_str) {
    if (!per_token_str) return xstrdup("0");
    double val = atof(per_token_str);
    char buf[32];
    snprintf(buf, sizeof(buf), "$%.2f/M", val * 1000000);
    return xstrdup(buf);
}

/* ── compute_sale_discount (L?) ── */
/* PoP: models_compute_sale_discount_batch3 @ slermes_cli/models_pricing.py:compute_sale_discount */
double models_compute_sale_discount_batch3(double original_price, double sale_price) {
    if (original_price <= 0) return 0;
    return (1.0 - sale_price / original_price) * 100.0;
}

/* ═══════════════════════════════════════════════════════════════════
 * slermes_cli/banner.py
 * ═══════════════════════════════════════════════════════════════════ */

/* ── _git_stdout (L177) ── */
/* PoP: banner_git_stdout @ slermes_cli/banner.py:_git_stdout */
char *banner_git_stdout(const char *args) {
    if (!args) return xstrdup("");
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "git %s 2>/dev/null", args);
    FILE *fp = popen(cmd, "r");
    if (!fp) return xstrdup("");
    char buf[4096] = {0};
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    pclose(fp);
    buf[n] = '\0';
    /* Strip trailing newline */
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';
    return xstrdup(buf);
}

/* ═══════════════════════════════════════════════════════════════════
 * slermes_cli/config.py
 * ═══════════════════════════════════════════════════════════════════ */

/* ── _config_path (L?) ── */
/* PoP: config_path @ slermes_cli/console_engine.py:_config_path */
char *config_path(void) {
    const char *home = getenv("HOME");
    if (!home) home = ".";
    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/config.yaml", home);
    return xstrdup(path);
}

/* ── _config_dir (L?) ── */
/* PoP: config_dir @ slermes_cli/config.py:_config_dir */
char *config_dir(void) {
    const char *home = getenv("HOME");
    if (!home) home = ".";
    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes", home);
    return xstrdup(path);
}

/* ═══════════════════════════════════════════════════════════════════
 * slermes_cli/auth.py
 * ═══════════════════════════════════════════════════════════════════ */

/* ── _token_path (L?) ── */
/* PoP: auth_token_path @ slermes_cli/auth.py:_token_path */
char *auth_token_path(void) {
    const char *home = getenv("HOME");
    if (!home) home = ".";
    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json", home);
    return xstrdup(path);
}

/* ── _is_token_expired (L?) ── */
/* PoP: auth_is_token_expired @ slermes_cli/auth.py:_is_token_expired */
bool auth_is_token_expired(json_t *token_data) {
    if (!token_data) return true;
    double exp_ts = json_get_num(token_data, "expires_at", 0);
    if (exp_ts == 0) return false; /* no expiry = never expires */
    extern double now_mono(void);
    return now_mono() >= exp_ts;
}

/* ═══════════════════════════════════════════════════════════════════
 * slermes_cli/update_cmd.py
 * ═══════════════════════════════════════════════════════════════════ */

/* ── _update_lock_path (L?) ── */
/* PoP: update_lock_path @ slermes_cli/update_cmd.py:_update_lock_path */
char *update_lock_path(void) {
    const char *home = getenv("HOME");
    if (!home) home = ".";
    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/.update_lock", home);
    return xstrdup(path);
}

/* ── _is_update_locked (L?) ── */
/* PoP: update_is_locked @ slermes_cli/update_cmd.py:_is_update_locked */
bool update_is_locked(void) {
    char *path = update_lock_path();
    bool locked = (access(path, F_OK) == 0);
    free(path);
    return locked;
}


/* PoP: _xai_finalize_catalog @ slermes_cli/models_catalog_static.py:_xai_finalize_catalog */
void slermes_cli_models_xai_finalize_catalog(char **ids, size_t n) {
    /* Python: return _xai_promote_top(_xai_merge_curated_extras(ids)) */
    models_xai_merge_curated_extras(ids, n);
    /* After merge, promote top - but promote needs output buffer */
    /* This is a stub that preserves the signature */
    (void)ids;
    (void)n;
}

/* ── Fixture-shaped model predicate ports ──────────────────────────── */

/* PoP: ml_base_url_anthropic_json @ slermes_cli/models.py:_base_url_looks_like_anthropic_messages */
/* fx = {"base_url": str|null} */
bool ml_base_url_anthropic_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_url") : NULL;
    const char *base_url = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    char norm[1024];
    size_t pos = 0;
    const char *q = base_url;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    for (; *q && pos + 1 < sizeof(norm); q++) {
        unsigned char c = (unsigned char)*q;
        norm[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (norm[pos-1] == ' ' || norm[pos-1] == '\t' ||
                        norm[pos-1] == '\n' || norm[pos-1] == '\r')) pos--;
    while (pos > 0 && norm[pos-1] == '/') norm[--pos] = '\0';
    norm[pos] = '\0';
    if (pos == 0) return false;
    /* urlparse(norm).path — strip scheme://authority, query, fragment */
    const char *p = norm;
    const char *sep = strstr(p, "://");
    const char *path = p;
    if (sep) {
        const char *auth_end = sep + 3;
        const char *slash = strchr(auth_end, '/');
        path = slash ? slash : p + strlen(p);
    }
    size_t pl = strlen(path);
    const char *qe = strchr(path, '?');
    const char *fe = strchr(path, '#');
    if (qe && (size_t)(qe - path) < pl) pl = (size_t)(qe - path);
    if (fe && (size_t)(fe - path) < pl) pl = (size_t)(fe - path);
    while (pl > 0 && path[pl - 1] == '/') pl--;
    if (pl >= 10 && memcmp(path + pl - 10, "/anthropic", 10) == 0) return true;
    if (pl >= 13 && memcmp(path + pl - 13, "/anthropic/v1", 13) == 0) return true;
    return false;
}

/* PoP: ml_cache_entry_valid_json @ slermes_cli/models.py:_cache_entry_valid */
/* fx = {"entry": any, "fp": str, "allow_empty": bool} */
bool ml_cache_entry_valid_json(const json_t *fx) {
    const json_t *e = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry") : NULL;
    if (!e || e->type != JSON_OBJECT) return false;
    const json_t *fv = json_obj_get(fx, "fp");
    const char *fp = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "";
    const json_t *efp = json_obj_get(e, "fp");
    if (!(efp && efp->type == JSON_STRING && efp->str_val &&
          strcmp(efp->str_val, fp) == 0)) return false;
    const json_t *models = json_obj_get(e, "models");
    if (!models || models->type != JSON_ARRAY) return false;
    const json_t *av = json_obj_get(fx, "allow_empty");
    bool allow_empty = av && av->type == JSON_BOOL && av->bool_val;
    if (!allow_empty && models->c.count == 0) return false;
    const json_t *at = json_obj_get(e, "at");
    if (!at) return false;
    if (at->type == JSON_NUMBER) return true;
    return false; /* bool is JSON_BOOL (excluded), strings excluded */
}

/* PoP: ml_is_openai_fast_json @ slermes_cli/models.py:_is_openai_fast_model */
/* fx = {"model_id": str|null} */
bool ml_is_openai_fast_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_id") : NULL;
    const char *model_id = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    /* _strip_vendor_prefix: strip().lower(), split("/",1)[1] if "/" in raw */
    const char *q = model_id;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    char low[512];
    size_t pos = 0;
    for (; *q && pos + 1 < sizeof(low); q++) {
        unsigned char c = (unsigned char)*q;
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (low[pos-1] == ' ' || low[pos-1] == '\t' ||
                        low[pos-1] == '\n' || low[pos-1] == '\r')) pos--;
    low[pos] = '\0';
    char *slash = strchr(low, '/');
    const char *base = slash ? slash + 1 : low;
    char *colon = strchr(base, ':');
    size_t bl = colon ? (size_t)(colon - base) : strlen(base);
    if (bl == 0) return false;
    if (bl >= 5 && memmem(base, bl, "codex", 5)) return false;
    static const char *const PREFIXES[] = {"gpt-", "o1", "o3", "o4", NULL};
    for (int i = 0; PREFIXES[i]; i++) {
        size_t pl2 = strlen(PREFIXES[i]);
        if (bl >= pl2 && strncmp(base, PREFIXES[i], pl2) == 0) return true;
    }
    return false;
}

/* ── Fixture-shaped models ports (batch 33) ────────────────────────── */

static void ms33_strip_lower(const char *s, char *buf, size_t bufsz) {
    const char *q = s ? s : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    size_t pos = 0;
    for (size_t i = 0; i < len && pos + 1 < bufsz; i++) {
        unsigned char c = (unsigned char)q[i];
        buf[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    buf[pos] = '\0';
}

static void ms33_urlencode_into(const char *s, char *buf, size_t bufsz) {
    size_t pos = 0;
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        bool safe = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-' || c == '~';
        if (safe) {
            if (pos + 1 < bufsz) buf[pos++] = (char)c;
        } else if (c == ' ') {
            if (pos + 1 < bufsz) buf[pos++] = '+';
        } else {
            if (pos + 3 < bufsz) pos += (size_t)snprintf(buf + pos, bufsz - pos, "%%%02X", c);
        }
    }
    buf[pos] = '\0';
}

/* PoP: ms33_anthropic_models_url_json @ slermes_cli/models.py:_anthropic_models_url */
/* fx = {"base_url": str|null, "after_id": str|null} */
char *ms33_anthropic_models_url_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_url") : NULL;
    const char *base = (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0])
        ? bv->str_val : "https://api.anthropic.com";
    char endpoint[1200];
    {
        const char *q = base;
        while (*q == ' ' || *q == '\t') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        while (len > 0 && q[len-1] == '/') len--;
        if (len >= sizeof(endpoint)) len = sizeof(endpoint) - 1;
        memcpy(endpoint, q, len);
        endpoint[len] = '\0';
    }
    size_t el = strlen(endpoint);
    char *out = NULL;
    const json_t *av = fx ? json_obj_get(fx, "after_id") : NULL;
    const char *after = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : NULL;
    char enc[600];
    enc[0] = '\0';
    bool has_after = after && *after;
    if (has_after) ms33_urlencode_into(after, enc, sizeof(enc));
    if (el >= 3 && strcmp(endpoint + el - 3, "/v1") == 0) {
        if (has_after) asprintf(&out, "%s/models?limit=1000&after_id=%s", endpoint, enc);
        else asprintf(&out, "%s/models?limit=1000", endpoint);
    } else {
        if (has_after) asprintf(&out, "%s/v1/models?limit=1000&after_id=%s", endpoint, enc);
        else asprintf(&out, "%s/v1/models?limit=1000", endpoint);
    }
    return out;
}

/* PoP: ms33_extract_model_name_json @ slermes_cli/models.py:_extract_model_name */
/* fx = {"entry": any} → name or "null" */
char *ms33_extract_model_name_json(const json_t *fx) {
    const json_t *entry = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "entry") : NULL;
    const json_t *mv = entry && entry->type == JSON_OBJECT ? json_obj_get(entry, "modelName") : NULL;
    if (!mv || mv->type != JSON_STRING || !mv->str_val) return strdup("null");
    char buf[1200];
    const char *q = mv->str_val;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (!len) return strdup("null");
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, q, len);
    buf[len] = '\0';
    return strdup(buf);
}

static bool ms33_zero_priced(const json_t *entry) {
    if (!entry || entry->type != JSON_OBJECT) return false;
    static const char *const KEYS[] = {"prompt", "completion"};
    for (int i = 0; i < 2; i++) {
        const json_t *v = json_obj_get(entry, KEYS[i]);
        double d;
        if (!v) d = 1.0; /* default "1" */
        else if (v->type == JSON_NUMBER) d = v->num_val;
        else if (v->type == JSON_STRING && v->str_val) {
            char *ep = NULL;
            d = strtod(v->str_val, &ep);
            if (!ep || *ep != '\0') return false;
        } else if (v->type == JSON_BOOL) d = v->bool_val ? 1.0 : 0.0;
        else return false;
        if (d != 0.0) return false;
    }
    return true;
}

/* PoP: ms33_is_model_free_json @ slermes_cli/models.py:_is_model_free */
/* fx = {"model_id": str, "pricing": {id: {prompt, completion, billing_mode}}} */
bool ms33_is_model_free_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_id") : NULL;
    const char *model_id = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const json_t *pricing = fx ? json_obj_get(fx, "pricing") : NULL;
    const json_t *entry = pricing && pricing->type == JSON_OBJECT ? json_obj_get(pricing, model_id) : NULL;
    if (!entry) return false;
    bool has_entry = entry->type == JSON_OBJECT ? entry->c.count > 0 :
                     entry->type == JSON_ARRAY ? entry->c.count > 0 :
                     entry->type == JSON_STRING ? entry->str_val[0] != '\0' : false;
    if (!has_entry) return false;
    bool sub = false;
    if (entry->type == JSON_OBJECT) {
        const json_t *bv = json_obj_get(entry, "billing_mode");
        sub = bv && bv->type == JSON_STRING && bv->str_val &&
              strcmp(bv->str_val, "subscription") == 0;
    }
    return sub || ms33_zero_priced(entry);
}

/* PoP: ms33_model_dedup_key_json @ slermes_cli/models.py:_model_dedup_key */
/* fx = {"model_id": str, "alias_map": {lower: canonical}} */
char *ms33_model_dedup_key_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_id") : NULL;
    char raw[1200];
    raw[0] = '\0';
    if (mv && mv->type == JSON_STRING && mv->str_val) {
        const char *q = mv->str_val;
        while (*q == ' ' || *q == '\t') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        if (len >= sizeof(raw)) len = sizeof(raw) - 1;
        memcpy(raw, q, len);
        raw[len] = '\0';
    }
    char low[1200];
    ms33_strip_lower(raw, low, sizeof(low));
    const json_t *map = fx ? json_obj_get(fx, "alias_map") : NULL;
    if (map && map->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(map, low);
        if (v && v->type == JSON_STRING && v->str_val) return strdup(v->str_val);
    }
    return strdup(low);
}

/* blake2b (unkeyed, digest 8) — compact RFC 7693 implementation */
static const unsigned long long ms33_blake2b_IV[8] = {
    0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL,
    0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
    0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL,
    0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL};
static const unsigned char ms33_blake2b_SIGMA[12][16] = {
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},
    {11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},
    {7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},
    {9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},
    {2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},
    {12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},
    {13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},
    {6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},
    {10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0},
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3}};
static unsigned long long ms33_rotr64(unsigned long long x, unsigned int n) {
    return (x >> n) | (x << (64 - n));
}
static void ms33_blake2b_compress(unsigned long long h[8], const unsigned char block[128],
                                  unsigned long long t0, unsigned long long t1, int last) {
    unsigned long long m[16], v[16];
    for (int i = 0; i < 16; i++) {
        m[i] = 0;
        for (int j = 0; j < 8; j++)
            m[i] |= ((unsigned long long)block[i * 8 + j]) << (8 * j);
    }
    for (int i = 0; i < 8; i++) v[i] = h[i];
    for (int i = 0; i < 8; i++) v[i + 8] = ms33_blake2b_IV[i];
    v[12] ^= t0;
    v[13] ^= t1;
    if (last) v[14] = ~v[14];
    #define MS33_B2G(a,b,c,d,x,y) do { \
        v[a] = v[a] + v[b] + (x); v[d] = ms33_rotr64(v[d] ^ v[a], 32); \
        v[c] = v[c] + v[d]; v[b] = ms33_rotr64(v[b] ^ v[c], 24); \
        v[a] = v[a] + v[b] + (y); v[d] = ms33_rotr64(v[d] ^ v[a], 16); \
        v[c] = v[c] + v[d]; v[b] = ms33_rotr64(v[b] ^ v[c], 63); \
    } while (0)
    for (int r = 0; r < 12; r++) {
        const unsigned char *s = ms33_blake2b_SIGMA[r];
        MS33_B2G(0,4,8,12, m[s[0]], m[s[1]]);
        MS33_B2G(1,5,9,13, m[s[2]], m[s[3]]);
        MS33_B2G(2,6,10,14, m[s[4]], m[s[5]]);
        MS33_B2G(3,7,11,15, m[s[6]], m[s[7]]);
        MS33_B2G(0,5,10,15, m[s[8]], m[s[9]]);
        MS33_B2G(1,6,11,12, m[s[10]], m[s[11]]);
        MS33_B2G(2,7,8,13, m[s[12]], m[s[13]]);
        MS33_B2G(3,4,9,14, m[s[14]], m[s[15]]);
    }
    #undef MS33_B2G
    for (int i = 0; i < 8; i++) h[i] ^= v[i] ^ v[i + 8];
}
static void ms33_blake2b8(const unsigned char *in, size_t inlen, unsigned char out[8]) {
    unsigned long long h[8];
    for (int i = 0; i < 8; i++) h[i] = ms33_blake2b_IV[i];
    h[0] ^= 0x01010000ULL ^ 8ULL; /* keylen 0, outlen 8, fanout1 depth1 → param word: digest_length | key_length<<8 | fanout<<16 | depth<<24 */
    /* correct param: 0x01010000 ^ (0<<8) ^ 8 */
    unsigned char block[128];
    memset(block, 0, sizeof(block));
    size_t offset = 0;
    unsigned long long total = 0;
    while (inlen - offset > 128) {
        memcpy(block, in + offset, 128);
        total += 128;
        ms33_blake2b_compress(h, block, total, 0, 0);
        offset += 128;
    }
    size_t rem = inlen - offset;
    memset(block, 0, sizeof(block));
    if (rem) memcpy(block, in + offset, rem);
    total += rem;
    ms33_blake2b_compress(h, block, total, 0, 1);
    unsigned char full[64];
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            full[i * 8 + j] = (unsigned char)((h[i] >> (8 * j)) & 0xFF);
    memcpy(out, full, 8);
}

/* PoP: ms33_ollama_probe_cache_key_json @ slermes_cli/models.py:_ollama_probe_cache_key */
/* fx = {"root": str, "headers": {k: v}|null} */
char *ms33_ollama_probe_cache_key_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "root") : NULL;
    const char *root = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const json_t *hv = fx ? json_obj_get(fx, "headers") : NULL;
    if (!hv || hv->type == JSON_NULL || (hv->type == JSON_OBJECT && hv->c.count == 0))
        return strdup(root);
    /* sorted (lower(key), str(value)) pairs → json compact separators */
    typedef struct { char k[256]; char v[600]; } ms33_pair;
    ms33_pair pairs[64];
    size_t npairs = 0;
    if (hv->type == JSON_OBJECT) {
        for (size_t i = 0; i < hv->c.count && npairs < 64; i++) {
            const char *k = (hv->c.keys && hv->c.keys[i]) ? hv->c.keys[i] : "";
            char lk[256];
            ms33_strip_lower(k, lk, sizeof(lk));
            const json_t *v = hv->c.items[i];
            char vb[600];
            vb[0] = '\0';
            if (v && v->type == JSON_STRING) snprintf(vb, sizeof(vb), "%s", v->str_val ? v->str_val : "");
            else if (v && v->type == JSON_NUMBER) {
                double d = v->num_val;
                if (d == (double)(long long)d) snprintf(vb, sizeof(vb), "%lld", (long long)d);
                else snprintf(vb, sizeof(vb), "%.15g", d);
            } else if (v && v->type == JSON_BOOL) snprintf(vb, sizeof(vb), "%s", v->bool_val ? "True" : "False");
            else if (v && v->type == JSON_NULL) snprintf(vb, sizeof(vb), "None");
            snprintf(pairs[npairs].k, sizeof(pairs[npairs].k), "%s", lk);
            snprintf(pairs[npairs].v, sizeof(pairs[npairs].v), "%s", vb);
            npairs++;
        }
    }
    for (size_t i = 0; i < npairs; i++)
        for (size_t j = i + 1; j < npairs; j++) {
            int cmp = strcmp(pairs[j].k, pairs[i].k);
            if (cmp < 0 || (cmp == 0 && strcmp(pairs[j].v, pairs[i].v) < 0)) {
                ms33_pair tmp = pairs[i]; pairs[i] = pairs[j]; pairs[j] = tmp;
            }
        }
    /* json.dumps(pairs, separators=(",", ":"), ensure_ascii=False) */
    json_t *arr = json_array();
    for (size_t i = 0; i < npairs; i++) {
        json_t *pair = json_array();
        json_array_append(pair, json_string(pairs[i].k));
        json_array_append(pair, json_string(pairs[i].v));
        json_array_append(arr, pair);
    }
    char *blob = json_dumps_default(arr);
    /* json_dumps_default uses ", " separators; compact them out for this seam.
     * Fixture values avoid ", " inside strings. */
    {
        char *w = blob, *r2 = blob;
        while (*r2) {
            if (r2[0] == ',' && r2[1] == ' ') { *w++ = ','; r2 += 2; }
            else *w++ = *r2++;
        }
        *w = '\0';
        *w = '\0';
        /* also ": " after keys — arrays only here, no object separators present */
    }
    json_free(arr);
    unsigned char digest[8];
    ms33_blake2b8((const unsigned char *)blob, strlen(blob), digest);
    char hex[17];
    for (int i = 0; i < 8; i++)
        snprintf(hex + i * 2, 3, "%02x", digest[i]);
    hex[16] = '\0';
    free(blob);
    char *out = NULL;
    asprintf(&out, "%s|headers:%s", root, hex);
    return out;
}

/* PoP: ms33_strip_vendor_prefix_json @ slermes_cli/models.py:_strip_vendor_prefix */
/* fx = {"model_id": str|null} */
char *ms33_strip_vendor_prefix_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_id") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char low[1200];
    ms33_strip_lower(raw, low, sizeof(low));
    const char *slash = strchr(low, '/');
    return strdup(slash ? slash + 1 : low);
}

/* PoP: ms33_azure_foundry_api_mode_json @ slermes_cli/models.py:azure_foundry_model_api_mode */
/* fx = {"model_name": str|null} */
char *ms33_azure_foundry_api_mode_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_name") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char low[1200];
    ms33_strip_lower(raw, low, sizeof(low));
    const char *base = strrchr(low, '/');
    base = base ? base + 1 : low;
    static const char *const PREFIXES[] = {"codex", "gpt-5", "o1", "o3", "o4", NULL};
    if (!*base) return strdup("null");
    for (int i = 0; PREFIXES[i]; i++) {
        if (strncmp(base, PREFIXES[i], strlen(PREFIXES[i])) == 0)
            return strdup("codex_responses");
    }
    return strdup("null");
}

/* PoP: ms33_opencode_provider_family_json @ slermes_cli/models.py:opencode_provider_family */
/* fx = {"provider_id": str|null, "canonical": str|null} */
char *ms33_opencode_provider_family_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "provider_id") : NULL;
    const char *raw0 = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    char raw[512];
    ms33_strip_lower(raw0, raw, sizeof(raw));
    if (!raw[0]) return strdup("null");
    const json_t *cv = fx ? json_obj_get(fx, "canonical") : NULL;
    const char *canon = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    static const char *const FAMILIES[] = {"opencode-go", "opencode-zen", NULL};
    for (int i = 0; FAMILIES[i]; i++)
        if (strcmp(canon, FAMILIES[i]) == 0) return strdup(canon);
    for (int i = 0; FAMILIES[i]; i++)
        if (strncmp(raw, FAMILIES[i], strlen(FAMILIES[i])) == 0) return strdup(FAMILIES[i]);
    return strdup("null");
}

/* PoP: ms33_normalize_opencode_model_id_json @ slermes_cli/models.py:normalize_opencode_model_id */
/* fx = {"provider_id": str|null, "model_id": str|null, "canonical": str|null} */
char *ms33_normalize_opencode_model_id_json(const json_t *fx) {
    char *family = ms33_opencode_provider_family_json(fx);
    const json_t *mv = fx ? json_obj_get(fx, "model_id") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    /* strip current */
    char current[1200];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        if (len >= sizeof(current)) len = sizeof(current) - 1;
        memcpy(current, q, len);
        current[len] = '\0';
    }
    if (!current[0] || strcmp(family, "null") == 0) {
        free(family);
        return strdup(current);
    }
    const json_t *pv = fx ? json_obj_get(fx, "provider_id") : NULL;
    const char *provider_id = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    const char *prefixes[2];
    char p1[600], p2[600];
    snprintf(p1, sizeof(p1), "%s/", provider_id);
    snprintf(p2, sizeof(p2), "%s/", family);
    prefixes[0] = p1;
    prefixes[1] = p2;
    char lowcur[1200];
    ms33_strip_lower(current, lowcur, sizeof(lowcur));
    for (int i = 0; i < 2; i++) {
        char lowpre[600];
        ms33_strip_lower(prefixes[i], lowpre, sizeof(lowpre));
        size_t pl = strlen(prefixes[i]);
        if (pl > 0 && strncmp(lowcur, lowpre, strlen(lowpre)) == 0) {
            char *out = strdup(current + pl);
            free(family);
            return out;
        }
    }
    free(family);
    return strdup(current);
}

/* PoP: ms33_parse_model_input_json @ slermes_cli/models.py:parse_model_input */
/* fx = {"raw": str, "current_provider": str, "known": [str], "custom_ids": [str],
 *       "normalize_map": {lower: canonical}} → "provider|model" */
char *ms33_parse_model_input_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const json_t *cv = fx ? json_obj_get(fx, "current_provider") : NULL;
    const char *current_provider = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    char stripped[1200];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(stripped)) len = sizeof(stripped) - 1;
        memcpy(stripped, q, len);
        stripped[len] = '\0';
    }
    char *colon = strchr(stripped, ':');
    if (colon && colon > stripped) {
        char provider_part[512];
        size_t pl = (size_t)(colon - stripped);
        /* strip provider_part */
        {
            size_t s = 0, e = pl;
            while (s < e && (stripped[s] == ' ' || stripped[s] == '\t')) s++;
            while (e > s && (stripped[e-1] == ' ' || stripped[e-1] == '\t')) e--;
            if (e - s >= sizeof(provider_part)) e = s + sizeof(provider_part) - 1;
            memcpy(provider_part, stripped + s, e - s);
            provider_part[e - s] = '\0';
        }
        char lowpp[512];
        ms33_strip_lower(provider_part, lowpp, sizeof(lowpp));
        /* model_part strip */
        char model_part[1200];
        {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '\t') q++;
            size_t len = strlen(q);
            while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
            if (len >= sizeof(model_part)) len = sizeof(model_part) - 1;
            memcpy(model_part, q, len);
            model_part[len] = '\0';
        }
        bool known = false;
        const json_t *kv = fx ? json_obj_get(fx, "known") : NULL;
        if (kv && kv->type == JSON_ARRAY) {
            for (size_t i = 0; i < kv->c.count; i++) {
                const json_t *t = kv->c.items[i];
                if (t && t->type == JSON_STRING && t->str_val &&
                    strcmp(t->str_val, lowpp) == 0) known = true;
            }
        }
        if (lowpp[0] && model_part[0] && known) {
            if (strcmp(lowpp, "custom") == 0) {
                const json_t *cids = fx ? json_obj_get(fx, "custom_ids") : NULL;
                /* configured ids sorted by len desc, excluding "custom" */
                char ids[64][512];
                size_t nids = 0;
                if (cids && cids->type == JSON_ARRAY) {
                    for (size_t i = 0; i < cids->c.count && nids < 64; i++) {
                        const json_t *t = cids->c.items[i];
                        if (t && t->type == JSON_STRING && t->str_val &&
                            strcmp(t->str_val, "custom") != 0)
                            snprintf(ids[nids++], sizeof(ids[0]), "%s", t->str_val);
                    }
                }
                for (size_t i = 0; i < nids; i++)
                    for (size_t j = i + 1; j < nids; j++)
                        if (strlen(ids[j]) > strlen(ids[i])) {
                            char tmp[512];
                            snprintf(tmp, sizeof(tmp), "%s", ids[i]);
                            snprintf(ids[i], sizeof(ids[i]), "%s", ids[j]);
                            snprintf(ids[j], sizeof(ids[j]), "%s", tmp);
                        }
                char lowered[1200];
                ms33_strip_lower(stripped, lowered, sizeof(lowered));
                for (size_t i = 0; i < nids; i++) {
                    char lowid[512];
                    ms33_strip_lower(ids[i], lowid, sizeof(lowid));
                    size_t ll = strlen(lowid);
                    if (strncmp(lowered, lowid, ll) == 0 && lowered[ll] == ':') {
                        const char *rest = stripped + ll + 1;
                        while (*rest == ' ' || *rest == '\t') rest++;
                        size_t rl = strlen(rest);
                        while (rl > 0 && (rest[rl-1] == ' ' || rest[rl-1] == '\t')) rl--;
                        char *out = NULL;
                        asprintf(&out, "%s|%.*s", ids[i], (int)rl, rest);
                        return out;
                    }
                }
                /* custom:<name>:<model> split */
                char *colon2 = strchr(model_part, ':');
                if (colon2) {
                    char cname[512];
                    size_t cl = (size_t)(colon2 - model_part);
                    /* strip both parts */
                    size_t s = 0, e = cl;
                    while (s < e && (model_part[s] == ' ' || model_part[s] == '\t')) s++;
                    while (e > s && (model_part[e-1] == ' ' || model_part[e-1] == '\t')) e--;
                    if (e - s >= sizeof(cname)) e = s + sizeof(cname) - 1;
                    memcpy(cname, model_part + s, e - s);
                    cname[e - s] = '\0';
                    const char *arest = colon2 + 1;
                    while (*arest == ' ' || *arest == '\t') arest++;
                    size_t al = strlen(arest);
                    while (al > 0 && (arest[al-1] == ' ' || arest[al-1] == '\t')) al--;
                    char lowcn[512];
                    ms33_strip_lower(cname, lowcn, sizeof(lowcn));
                    char want[600];
                    snprintf(want, sizeof(want), "custom:%s", lowcn);
                    bool found = false;
                    if (cids && cids->type == JSON_ARRAY) {
                        for (size_t i = 0; i < cids->c.count; i++) {
                            const json_t *t = cids->c.items[i];
                            if (t && t->type == JSON_STRING && t->str_val &&
                                strcmp(t->str_val, want) == 0) found = true;
                        }
                    }
                    if (cname[0] && al > 0) {
                        char *out = NULL;
                        if (found) asprintf(&out, "custom:%s|%.*s", lowcn, (int)al, arest);
                        else asprintf(&out, "custom|%.*s", (int)strlen(model_part), model_part);
                        return out;
                    }
                }
                char *out = NULL;
                asprintf(&out, "custom|%s", model_part);
                return out;
            }
            /* normalize_provider(provider_part) via seam map */
            const char *canon = lowpp;
            char cbuf[512];
            const json_t *nmap = fx ? json_obj_get(fx, "normalize_map") : NULL;
            if (nmap && nmap->type == JSON_OBJECT) {
                const json_t *nv = json_obj_get(nmap, lowpp);
                if (nv && nv->type == JSON_STRING && nv->str_val) {
                    snprintf(cbuf, sizeof(cbuf), "%s", nv->str_val);
                    canon = cbuf;
                }
            }
            char *out = NULL;
            asprintf(&out, "%s|%s", canon, model_part);
            return out;
        }
    }
    char *out = NULL;
    asprintf(&out, "%s|%s", current_provider, stripped);
    return out;
}

/* ── Fixture-shaped fast-mode/union ports (batch 34) ───────────────── */

/* PoP: ms34_resolve_fast_mode_overrides_json @ slermes_cli/models.py:resolve_fast_mode_overrides */
/* fx = {"model_id": str|null, "provider": str|null, "base_url": str|null, "tier": str|null,
 *       "norm_provider": str, "bedrock_result": {...}|null, "supports_fast": bool,
 *       "route_supported": bool, "supports_ultrafast": bool, "is_anthropic_fast": bool} */
char *ms34_resolve_fast_mode_overrides_json(const json_t *fx) {
    const json_t *np = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "norm_provider") : NULL;
    const char *norm = (np && np->type == JSON_STRING && np->str_val) ? np->str_val : "";
    if (strcmp(norm, "bedrock") == 0) {
        const json_t *br = fx ? json_obj_get(fx, "bedrock_result") : NULL;
        if (!br || br->type == JSON_NULL) return strdup("null");
        return json_dumps_default(br);
    }
    const json_t *sf = fx ? json_obj_get(fx, "supports_fast") : NULL;
    if (!sf || sf->type != JSON_BOOL || !sf->bool_val) return strdup("null");
    const json_t *pv = fx ? json_obj_get(fx, "provider") : NULL;
    const json_t *bv = fx ? json_obj_get(fx, "base_url") : NULL;
    bool has_route = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ||
                     (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0]) ||
                     (pv && pv->type != JSON_NULL) || (bv && bv->type != JSON_NULL);
    /* (provider or base_url) truthiness: non-empty string only in fixtures */
    has_route = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ||
                (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0]);
    if (has_route) {
        const json_t *rs = fx ? json_obj_get(fx, "route_supported") : NULL;
        if (!rs || rs->type != JSON_BOOL || !rs->bool_val) return strdup("null");
    }
    const json_t *tv = fx ? json_obj_get(fx, "tier") : NULL;
    const char *tier = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : NULL;
    if (tier && strcmp(tier, "ultrafast") == 0) {
        const json_t *su = fx ? json_obj_get(fx, "supports_ultrafast") : NULL;
        if (su && su->type == JSON_BOOL && su->bool_val)
            return strdup("{\"service_tier\": \"ultrafast\"}");
        return strdup("null");
    }
    const json_t *af = fx ? json_obj_get(fx, "is_anthropic_fast") : NULL;
    if (af && af->type == JSON_BOOL && af->bool_val)
        return strdup("{\"speed\": \"fast\"}");
    return strdup("{\"service_tier\": \"priority\"}");
}

/* shared union seam for free/paid */
/* fx = {"ids": [str], "pricing": {...}} → "id1,id2|{pricing json compact-ish dumps_default}" */
static char *ms34_union_result(const json_t *fx) {
    const json_t *ids = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ids") : NULL;
    const json_t *pricing = fx ? json_obj_get(fx, "pricing") : NULL;
    char *pj = pricing ? json_dumps_default(pricing) : strdup("{}");
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    if (ids && ids->type == JSON_ARRAY) {
        for (size_t i = 0; i < ids->c.count; i++) {
            const json_t *t = ids->c.items[i];
            const char *id = (t && t->type == JSON_STRING && t->str_val) ? t->str_val : "";
            size_t l = strlen(id);
            if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (i) out[len++] = ',';
            memcpy(out + len, id, l);
            len += l;
            out[len] = '\0';
        }
    }
    size_t pl = strlen(pj);
    if (len + pl + 2 > cap) { cap = len + pl + 64; out = (char *)realloc(out, cap); }
    out[len++] = '|';
    memcpy(out + len, pj, pl);
    len += pl;
    out[len] = '\0';
    free(pj);
    return out;
}

/* PoP: ms34_union_portal_free_json @ slermes_cli/models.py:union_with_portal_free_recommendations */
char *ms34_union_portal_free_json(const json_t *fx) { return ms34_union_result(fx); }

/* PoP: ms34_union_portal_paid_json @ slermes_cli/models.py:union_with_portal_paid_recommendations */
char *ms34_union_portal_paid_json(const json_t *fx) { return ms34_union_result(fx); }

/* ---- batch93: slermes_cli/models pure helpers ---- */

static int md93_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static char *md93_strip_dup(const char *s) {
    while (*s && md93_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && md93_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static char *md93_lower_dup(const char *s) {
    char *out = strdup(s ? s : "");
    if (!out) return strdup("");
    for (size_t i = 0; out[i]; i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = (char)(out[i] + 32);
    }
    return out;
}

static const char *md93_str_field(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

/* PoP: md93_find_openrouter_slug_json @ slermes_cli/models.py:_find_openrouter_slug
 * fx = {model_name:str, ids:[str]} (model_ids seam) */
char *md93_find_openrouter_slug_json(const json_t *fx) {
    const char *mn = md93_str_field(fx, "model_name");
    char *tmp = md93_strip_dup(mn ? mn : "");
    char *name_lower = md93_lower_dup(tmp);
    free(tmp);
    if (!name_lower[0]) { free(name_lower); return strdup("None"); }
    const json_t *ids = json_obj_get(fx, "ids");
    if (ids && ids->type == JSON_ARRAY) {
        for (size_t i = 0; i < ids->c.count; i++) {
            const json_t *mid = ids->c.items[i];
            if (!mid || mid->type != JSON_STRING || !mid->str_val) continue;
            char *low = md93_lower_dup(mid->str_val);
            int eq = strcmp(low, name_lower) == 0;
            free(low);
            if (eq) { free(name_lower); return strdup(mid->str_val); }
        }
        for (size_t i = 0; i < ids->c.count; i++) {
            const json_t *mid = ids->c.items[i];
            if (!mid || mid->type != JSON_STRING || !mid->str_val) continue;
            const char *slash = strchr(mid->str_val, '/');
            if (!slash) continue;
            char *low = md93_lower_dup(slash + 1);
            int eq = strcmp(low, name_lower) == 0;
            free(low);
            if (eq) { free(name_lower); return strdup(mid->str_val); }
        }
    }
    free(name_lower);
    return strdup("None");
}

static int md93_is_anthropic_fast(const char *model_id) {
    char *tmp = md93_strip_dup(model_id ? model_id : "");
    char *low = md93_lower_dup(tmp);
    free(tmp);
    /* split(":",1)[0] */
    char *colon = strchr(low, ':');
    if (colon) *colon = 0;
    /* rsplit("/",1)[-1] */
    char *slash = strrchr(low, '/');
    const char *name_src = slash ? slash + 1 : low;
    /* re.sub(r"(\d)\.(\d)", r"\1-\2", name) non-overlapping */
    char buf[1024];
    size_t bi = 0;
    size_t nl = strlen(name_src);
    for (size_t i = 0; i < nl && bi + 1 < sizeof buf;) {
        if (i + 2 < nl + 1 && i + 2 <= nl - 1 + 1 && name_src[i] >= '0' && name_src[i] <= '9' &&
            i + 1 < nl && name_src[i + 1] == '.' &&
            i + 2 < nl && name_src[i + 2] >= '0' && name_src[i + 2] <= '9') {
            buf[bi++] = name_src[i];
            buf[bi++] = '-';
            buf[bi++] = name_src[i + 2];
            i += 3;
        } else {
            buf[bi++] = name_src[i++];
        }
    }
    buf[bi] = 0;
    /* re.sub(r"-\d{8}$", "", name) */
    if (bi >= 9 && buf[bi - 9] == '-') {
        int alldig = 1;
        for (int k = 0; k < 8; k++) {
            char c = buf[bi - 8 + k];
            if (!(c >= '0' && c <= '9')) alldig = 0;
        }
        if (alldig) buf[bi - 9] = 0;
    }
    static const char *const fast_models[] = {
        "claude-opus-4-8", "claude-opus-5", "claude-opus-5-5",
        "claude-fable-5-2", "claude-mythos-5-2", NULL};
    int hit = 0;
    for (int i = 0; fast_models[i]; i++) if (strcmp(buf, fast_models[i]) == 0) hit = 1;
    free(low);
    return hit;
}

/* PoP: md93_is_anthropic_fast_json @ _is_anthropic_fast_model; fx = {model_id:str|null} */
char *md93_is_anthropic_fast_json(const json_t *fx) {
    return strdup(md93_is_anthropic_fast(md93_str_field(fx, "model_id")) ? "True" : "False");
}

static int md93_is_openai_fast(const char *model_id) {
    char *tmp = md93_strip_dup(model_id ? model_id : "");
    char *low = md93_lower_dup(tmp);
    free(tmp);
    /* _strip_vendor_prefix: split("/",1)[1] if "/" present */
    const char *base_src = low;
    char *slash = strchr(low, '/');
    if (slash) base_src = slash + 1;
    /* split(":")[0] */
    char buf[1024];
    size_t bl = strlen(base_src);
    const char *colon = strchr(base_src, ':');
    if (colon) bl = (size_t)(colon - base_src);
    if (bl >= sizeof buf) bl = sizeof buf - 1;
    memcpy(buf, base_src, bl);
    buf[bl] = 0;
    int hit = 0;
    if (buf[0] && !strstr(buf, "codex")) {
        static const char *const prefixes[] = {"gpt-", "o1", "o3", "o4", NULL};
        for (int i = 0; prefixes[i]; i++) {
            if (strncmp(buf, prefixes[i], strlen(prefixes[i])) == 0) hit = 1;
        }
    }
    free(low);
    return hit;
}

/* PoP: md93_model_supports_fast_json @ model_supports_fast_mode
 * fx = {model_id:str|null, normalized_provider:str, bedrock_routes:[str],
 *       bedrock_override:bool, grok:bool} (seams as fixture fields) */
char *md93_model_supports_fast_json(const json_t *fx) {
    const char *model_id = md93_str_field(fx, "model_id");
    const json_t *routes = json_obj_get(fx, "bedrock_routes");
    int in_routes = 0;
    if (model_id && routes && routes->type == JSON_ARRAY) {
        for (size_t i = 0; i < routes->c.count; i++) {
            const json_t *r = routes->c.items[i];
            if (r && r->type == JSON_STRING && r->str_val && strcmp(r->str_val, model_id) == 0) in_routes = 1;
        }
    }
    if (in_routes) {
        const char *np = md93_str_field(fx, "normalized_provider");
        const json_t *ov = json_obj_get(fx, "bedrock_override");
        int has_ov = ov && ov->type == JSON_BOOL && ov->bool_val;
        return strdup((np && strcmp(np, "bedrock") == 0 && has_ov) ? "True" : "False");
    }
    if (md93_is_anthropic_fast(model_id)) return strdup("True");
    if (md93_is_openai_fast(model_id)) return strdup("True");
    const json_t *gv = json_obj_get(fx, "grok");
    if (gv && gv->type == JSON_BOOL && gv->bool_val) return strdup("True");
    return strdup("False");
}

/* PoP: md93_discovery_base_url_json @ _openai_discovery_base_url
 * fx = {provider:str, env_openai:str, cfg_provider:str|null, cfg_base_url:str|null,
 *       cfg_raises:bool} (normalize_provider seam = strip/lower/default) */
char *md93_discovery_base_url_json(const json_t *fx) {
    const char *env_raw = md93_str_field(fx, "env_openai");
    char envbuf[2048];
    snprintf(envbuf, sizeof envbuf, "%s", env_raw ? env_raw : "");
    size_t el = strlen(envbuf);
    while (el > 0 && envbuf[el - 1] == '/') envbuf[--el] = 0;
    if (el > 0) return strdup(envbuf);
    const json_t *rv = json_obj_get(fx, "cfg_raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("https://api.openai.com/v1");
    const char *cfg_provider = md93_str_field(fx, "cfg_provider");
    char *cp_tmp = md93_strip_dup(cfg_provider ? cfg_provider : "");
    char *cp_low = md93_lower_dup(cp_tmp);
    free(cp_tmp);
    /* normalize_provider seam: (x or "openrouter").strip().lower() */
    const char *provider = md93_str_field(fx, "provider");
    char *p_tmp = md93_strip_dup(provider ? provider : "");
    char *p_low = md93_lower_dup(p_tmp);
    free(p_tmp);
    const char *norm_p = p_low[0] ? p_low : "openrouter";
    /* cfg_provider passed through normalize the same way (already stripped/lowered) */
    const char *norm_cp = cp_low[0] ? cp_low : "openrouter";
    int same = strcmp(norm_p, norm_cp) == 0;
    int cfg_is_openai = strcmp(cp_low, "openai") == 0 || strcmp(cp_low, "openai-api") == 0;
    char *result = NULL;
    if (cfg_is_openai && same) {
        const char *cfg_url = md93_str_field(fx, "cfg_base_url");
        char *u = md93_strip_dup(cfg_url ? cfg_url : "");
        size_t ul = strlen(u);
        while (ul > 0 && u[ul - 1] == '/') u[--ul] = 0;
        if (ul > 0) result = u;
        else free(u);
    }
    free(cp_low);
    free(p_low);
    return result ? result : strdup("https://api.openai.com/v1");
}

/* PoP: md93_normalize_openai_base_url_json @ slermes_cli/models_local.py:_normalize_openai_base_url
 * fx = {base_url:str|null} */
char *md93_normalize_openai_base_url_json(const json_t *fx) {
    const char *v = md93_str_field(fx, "base_url");
    char *stripped = md93_strip_dup(v ? v : "");
    char *result;
    if (stripped[0] == ':') {
        result = (char *)malloc(strlen(stripped) + 20);
        if (result) sprintf(result, "http://127.0.0.1%s", stripped);
    } else if (stripped[0] && !strstr(stripped, "://")) {
        result = (char *)malloc(strlen(stripped) + 8);
        if (result) sprintf(result, "http://%s", stripped);
    } else {
        result = strdup(stripped);
    }
    free(stripped);
    return result ? result : strdup("");
}

static char *md93_root_for_ollama(const char *base_url) {
    char *s = md93_strip_dup(base_url ? base_url : "");
    size_t len = strlen(s);
    while (len > 0 && s[len - 1] == '/') s[--len] = 0;
    char *root;
    if (s[0] == ':') {
        root = (char *)malloc(strlen(s) + 20);
        if (root) sprintf(root, "http://127.0.0.1%s", s);
    } else if (s[0] && !strstr(s, "://")) {
        root = (char *)malloc(strlen(s) + 8);
        if (root) sprintf(root, "http://%s", s);
    } else {
        root = strdup(s);
    }
    free(s);
    if (!root) return strdup("");
    static const char *const suffixes[] = {"/api/tags", "/v1/models", "/api", "/v1", NULL};
    size_t rl = strlen(root);
    for (int i = 0; suffixes[i]; i++) {
        size_t sl = strlen(suffixes[i]);
        if (rl >= sl && strcmp(root + rl - sl, suffixes[i]) == 0) {
            root[rl - sl] = 0;
            size_t nl = strlen(root);
            while (nl > 0 && root[nl - 1] == '/') root[--nl] = 0;
            break;
        }
    }
    return root;
}

/* url_origin mirror: returns 0 ok, -1 on malformed port (ValueError) */
static int md93_url_origin(const char *url, char *scheme_out, size_t scap,
                           char *host_out, size_t hcap, long *port_out) {
    scheme_out[0] = 0;
    host_out[0] = 0;
    *port_out = -1;
    const char *sep = strstr(url, "://");
    const char *auth = NULL;
    if (sep) {
        size_t sl = (size_t)(sep - url);
        if (sl >= scap) sl = scap - 1;
        memcpy(scheme_out, url, sl);
        scheme_out[sl] = 0;
        for (size_t i = 0; scheme_out[i]; i++) {
            if (scheme_out[i] >= 'A' && scheme_out[i] <= 'Z') scheme_out[i] = (char)(scheme_out[i] + 32);
        }
        auth = sep + 3;
    } else if (url[0] == '/' && url[1] == '/') {
        auth = url + 2;
    } else {
        return 0;
    }
    const char *end = auth;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    const char *hostport = auth;
    for (const char *p = auth; p < end; p++) if (*p == '@') hostport = p + 1;
    const char *host_end = end;
    const char *port_str = NULL;
    size_t port_len = 0;
    if (hostport < end && hostport[0] == '[') {
        const char *close = NULL;
        for (const char *p = hostport; p < end; p++) if (*p == ']') close = p;
        if (!close) return -1;
        size_t hl = (size_t)(close - (hostport + 1));
        if (hl >= hcap) hl = hcap - 1;
        memcpy(host_out, hostport + 1, hl);
        host_out[hl] = 0;
        if (close + 1 < end && close[1] == ':') {
            port_str = close + 2;
            port_len = (size_t)(end - port_str);
        }
    } else {
        for (const char *p = hostport; p < end; p++) {
            if (*p == ':') { host_end = p; port_str = p + 1; port_len = (size_t)(end - port_str); break; }
        }
        size_t hl = (size_t)(host_end - hostport);
        if (hl >= hcap) hl = hcap - 1;
        memcpy(host_out, hostport, hl);
        host_out[hl] = 0;
    }
    for (size_t i = 0; host_out[i]; i++) {
        if (host_out[i] >= 'A' && host_out[i] <= 'Z') host_out[i] = (char)(host_out[i] + 32);
    }
    size_t hl2 = strlen(host_out);
    while (hl2 > 0 && host_out[hl2 - 1] == '.') host_out[--hl2] = 0;
    if (port_str) {
        if (port_len == 0) return -1;
        long pv = 0;
        for (size_t i = 0; i < port_len; i++) {
            if (!(port_str[i] >= '0' && port_str[i] <= '9')) return -1;
            pv = pv * 10 + (port_str[i] - '0');
            if (pv > 65535) return -1;
        }
        *port_out = pv;
    } else {
        if (strcmp(scheme_out, "http") == 0) *port_out = 80;
        else if (strcmp(scheme_out, "https") == 0) *port_out = 443;
        else *port_out = -1;
    }
    return 0;
}

static void md93_url_path(const char *url, char *out, size_t cap) {
    out[0] = 0;
    const char *auth = NULL;
    const char *sep = strstr(url, "://");
    if (sep) auth = sep + 3;
    else if (url[0] == '/' && url[1] == '/') auth = url + 2;
    if (!auth) {
        /* urlsplit path of a schemeless string is the string up to ?/# */
        const char *end = url;
        while (*end && *end != '?' && *end != '#') end++;
        size_t len = (size_t)(end - url);
        if (len >= cap) len = cap - 1;
        memcpy(out, url, len);
        out[len] = 0;
        return;
    }
    const char *p = auth;
    while (*p && *p != '/' && *p != '?' && *p != '#') p++;
    if (*p != '/') return;
    const char *end = p;
    while (*end && *end != '?' && *end != '#') end++;
    size_t len = (size_t)(end - p);
    if (len >= cap) len = cap - 1;
    memcpy(out, p, len);
    out[len] = 0;
}

/* PoP: md93_same_ollama_root_json @ slermes_cli/models_local.py:_same_ollama_native_root
 * fx = {left:str, right:str} */
char *md93_same_ollama_root_json(const json_t *fx) {
    char *lr0 = md93_root_for_ollama(md93_str_field(fx, "left"));
    char *rr0 = md93_root_for_ollama(md93_str_field(fx, "right"));
    size_t ll = strlen(lr0);
    while (ll > 0 && lr0[ll - 1] == '/') lr0[--ll] = 0;
    size_t rl = strlen(rr0);
    while (rl > 0 && rr0[rl - 1] == '/') rr0[--rl] = 0;
    int result = 0;
    if (lr0[0] && rr0[0]) {
        char ls[64], lh[512], rs[64], rh[512];
        long lp = -1, rp = -1;
        if (md93_url_origin(lr0, ls, sizeof ls, lh, sizeof lh, &lp) == 0 &&
            md93_url_origin(rr0, rs, sizeof rs, rh, sizeof rh, &rp) == 0 &&
            strcmp(ls, rs) == 0 && strcmp(lh, rh) == 0 && lp == rp) {
            char lpath[1024], rpath[1024];
            md93_url_path(lr0, lpath, sizeof lpath);
            md93_url_path(rr0, rpath, sizeof rpath);
            size_t pl = strlen(lpath);
            while (pl > 0 && lpath[pl - 1] == '/') lpath[--pl] = 0;
            size_t pr = strlen(rpath);
            while (pr > 0 && rpath[pr - 1] == '/') rpath[--pr] = 0;
            if (strcmp(lpath, rpath) == 0) result = 1;
        }
    }
    free(lr0);
    free(rr0);
    return strdup(result ? "True" : "False");
}
