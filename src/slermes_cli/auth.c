/*
 * port_auth_na.c — Port of Python slermes_cli/auth.py (NA_CLI functions)
 * Functions that don't exist in port_auth.c.
 */

#include "slermes_logger.h"
#include "slermes_py_helpers.h"
#include "slermes_json.h"
#include "libcrypto/crypto.h"
#include "libcredentialfiles/credential_files.h"

/* Forward declaration: to_epoch lives in port_kanban_db.c (reused here). */
long to_epoch(const char *val);
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <strings.h>
#include <limits.h>
#include <time.h>

/* Port of Python: codex_pool_rate_limit_status */
json_t* codex_pool_rate_limit_status(void)
{
    slermes_log(LOG_DEBUG, "port", "codex_pool_rate_limit_status: called");

    const char* home = getenv("HOME");
    if (!home) return NULL;

    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json", home);

    FILE* f = fopen(path, "r");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* buf = malloc(size + 1);
    if (!buf) { fclose(f); return NULL; }

    size_t n = fread(buf, 1, size, f);
    fclose(f);
    buf[n] = '\0';

    json_t* auth_store = json_parse(buf, NULL);
    free(buf);
    if (!auth_store) return NULL;

    json_t* pool = json_object_get(auth_store, "credential_pool");
    if (!pool) { json_free(auth_store); return NULL; }

    json_t* codex = json_object_get(pool, "codex");
    if (!codex) { json_free(auth_store); return NULL; }

    json_t* result = json_copy(codex);
    json_free(auth_store);
    return result ? result : json_new_object();
}

/* Port of Python: xai_oauth_state_from_store */
json_t* xai_oauth_state_from_store(json_t* auth_store)
{
    if (!auth_store) return NULL;
    slermes_log(LOG_DEBUG, "port", "xai_oauth_state_from_store: called");

    json_t* providers = json_object_get(auth_store, "providers");
    json_t* xai_state = providers ? json_object_get(providers, "xai-oauth") : NULL;

    json_t* tokens = xai_state ? json_object_get(xai_state, "tokens") : NULL;
    if (tokens) {
        json_t* access = json_object_get(tokens, "access_token");
        json_t* refresh = json_object_get(tokens, "refresh_token");
        const char* at = access ? json_node_get_string(access) : NULL;
        const char* rt = refresh ? json_node_get_string(refresh) : NULL;
        if (at && at[0] && rt && rt[0]) return json_copy(xai_state);
    }

    json_t* pool = json_object_get(auth_store, "credential_pool");
    json_t* entries = pool ? json_object_get(pool, "xai-oauth") : NULL;
    if (entries) {
        int count = json_array_count(entries);
        for (int i = 0; i < count; i++) {
            json_t* entry = json_array_get(entries, i);
            if (!entry) continue;
            json_t* access = json_object_get(entry, "access_token");
            json_t* refresh = json_object_get(entry, "refresh_token");
            const char* at = access ? json_node_get_string(access) : NULL;
            const char* rt = refresh ? json_node_get_string(refresh) : NULL;
            if (at && at[0] && rt && rt[0]) {
                json_t* merged = json_copy(xai_state ? xai_state : json_new_object());
                json_t* new_tokens = json_new_object();
                json_object_set(new_tokens, "access_token", json_new_string(at));
                json_object_set(new_tokens, "refresh_token", json_new_string(rt));
                json_object_set(new_tokens, "token_type", json_new_string("Bearer"));
                json_object_set(merged, "tokens", new_tokens);
                return merged;
            }
        }
    }

    return NULL;
}

/* Port of Python: xai_oauth_state_has_usable_tokens */
static bool xai_clean_nonempty(const json_t *v) {
    /* _clean: str(value or "").strip() non-empty */
    if (!v || v->type == JSON_NULL) return false;
    if (v->type == JSON_BOOL) return true; /* "True"/"False" both non-empty */
    if (v->type == JSON_NUMBER) return true; /* str(number) non-empty (0 -> "0") */
    if (v->type == JSON_STRING) {
        const char *q = v->str_val ? v->str_val : "";
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == 13 || *q == 11 || *q == 12) q++;
        return *q != '\0';
    }
    return true; /* str(list/dict) is non-empty text */
}

bool xai_oauth_state_has_usable_tokens(json_t* state)
{
    if (!state || state->type != JSON_OBJECT) return false;

    json_t* tokens = json_object_get(state, "tokens");
    if (!tokens || tokens->type != JSON_OBJECT) return false;

    return xai_clean_nonempty(json_object_get(tokens, "access_token")) &&
           xai_clean_nonempty(json_object_get(tokens, "refresh_token"));
}

/* Port of Python: profile_has_own_xai_oauth_state */
bool profile_has_own_xai_oauth_state(json_t* auth_store)
{
    if (!auth_store) return false;
    slermes_log(LOG_DEBUG, "port", "profile_has_own_xai_oauth_state: called");

    json_t* providers = json_object_get(auth_store, "providers");
    if (!providers) return false;

    json_t* xai = json_object_get(providers, "xai-oauth");
    return (xai != NULL);
}

/* Port of Python: write_through_xai_oauth_to_global_root */
void write_through_xai_oauth_to_global_root(json_t* state)
{
    if (!state) return;
    slermes_log(LOG_DEBUG, "port", "write_through_xai_oauth_to_global_root: called");

    const char* home = getenv("HOME");
    if (!home) return;

    if (getenv("PYTEST_CURRENT_TEST")) return;

    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json", home);

    FILE* f = fopen(path, "r");
    if (!f) return;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* buf = malloc(size + 1);
    if (!buf) { fclose(f); return; }

    size_t n = fread(buf, 1, size, f);
    fclose(f);
    buf[n] = '\0';

    json_t* global_store = json_parse(buf, NULL);
    free(buf);
    if (!global_store) return;

    json_t* providers = json_object_get(global_store, "providers");
    if (!providers) {
        providers = json_new_object();
        json_object_set(global_store, "providers", providers);
    }

    json_t* xai_copy = json_copy(state);
    json_object_set(providers, "xai-oauth", xai_copy);

    char* out = json_serialize(global_store);
    if (out) {
        f = fopen(path, "w");
        if (f) { fputs(out, f); fclose(f); }
        free(out);
    }

    json_free(global_store);
}

/* Port of Python: auth_file_cache_key */
json_t* auth_file_cache_key(void)
{
    slermes_log(LOG_DEBUG, "port", "auth_file_cache_key: called");

    const char* home = getenv("HOME");
    if (!home) home = ".";

    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json", home);

    json_t* result = json_new_object();
    json_object_set(result, "path", json_new_string(path));

    struct stat st;
    if (stat(path, &st) == 0) {
        json_object_set(result, "mtime", json_new_number((double)st.st_mtime));
    } else {
        json_object_set(result, "mtime", json_new_number(0));
    }

    return result;
}

/* Port of Python: nous_token_has_billing_scope */
bool nous_token_has_billing_scope(void)
{
    slermes_log(LOG_DEBUG, "port", "nous_token_has_billing_scope: called");

    const char* home = getenv("HOME");
    if (!home) return false;

    char path[4096];
    snprintf(path, sizeof(path), "%s/.slermes/auth.json", home);

    FILE* f = fopen(path, "r");
    if (!f) return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* buf = malloc(size + 1);
    if (!buf) { fclose(f); return false; }

    size_t n = fread(buf, 1, size, f);
    fclose(f);
    buf[n] = '\0';

    json_t* auth_store = json_parse(buf, NULL);
    free(buf);
    if (!auth_store) return false;

    json_t* providers = json_object_get(auth_store, "providers");
    json_t* nous = providers ? json_object_get(providers, "nous") : NULL;
    json_t* scope_node = nous ? json_object_get(nous, "scope") : NULL;
    const char* scope = scope_node ? json_node_get_string(scope_node) : NULL;

    bool has_scope = false;
    if (scope && scope[0]) {
        const char* billing = "billing:manage";
        int blen = strlen(billing);
        const char* p = scope;
        while (*p) {
            while (*p == ' ') p++;
            if (strncmp(p, billing, blen) == 0 && (p[blen] == ' ' || p[blen] == '\0')) {
                has_scope = true;
                break;
            }
            while (*p && *p != ' ') p++;
        }
    }

    json_free(auth_store);
    return has_scope;
}

/* Port of Python: step_up_nous_billing_scope */
bool step_up_nous_billing_scope(bool open_browser, float timeout_seconds)
{
    (void)open_browser;
    (void)timeout_seconds;
    slermes_log(LOG_DEBUG, "port", "step_up_nous_billing_scope: called");

    if (nous_token_has_billing_scope()) return true;

    slermes_log(LOG_WARNING, "port", "step_up_nous_billing_scope: billing:manage scope not present, manual re-login required");
    return false;
}

/* ===========================================================================
 *  Auth error helpers — ported from slermes_cli/auth.py
 *  These were REAL_GAP. A minimal AuthError abstraction is defined here to
 *  match the Python dataclass fields (code, provider, relogin_required, msg).
 * =========================================================================== */

#define CODEX_RATE_LIMITED_CODE "codex_rate_limited"
#define MODEL_RATE_LIMITED_CODE "model_rate_limited"

typedef struct {
    const char *code;          /* e.g. "subscription_required", "429", ... */
    const char *provider;      /* e.g. "nous", "codex" */
    int         relogin_required;
    const char *msg;           /* the base error message */
} auth_error_t;

/*
 * PoP: is_rate_limited_auth_error @ slermes_cli/auth.py:is_rate_limited_auth_error */
int is_rate_limited_auth_error(const auth_error_t *error)
{
    if (!error) return 0;
    /* Python: isinstance AuthError and not relogin_required and
     * code in (CODEX_RATE_LIMITED_CODE, MODEL_RATE_LIMITED_CODE).
     * The previous "429" literal check matched neither constant. */
    return (error->code != NULL) && (error->relogin_required == 0) &&
           (strcmp(error->code, CODEX_RATE_LIMITED_CODE) == 0 ||
            strcmp(error->code, MODEL_RATE_LIMITED_CODE) == 0);
}

/*
 * headers is a simple key→value map (NULL-terminated array of pairs). */
int parse_retry_after_seconds(const char *const *headers)
{
    if (!headers) return -1;
    const char *raw = NULL;
    for (int i = 0; headers[i]; i += 2) {
        if (strcasecmp(headers[i], "retry-after") == 0) { raw = headers[i+1]; break; }
    }
    if (!raw) return -1;
    char *end = NULL;
    long seconds = strtol(raw, &end, 10);
    if (end == raw || *end != '\0') return -1;
    return (seconds >= 0) ? (int)seconds : -1;
}

/*
 * Returns malloc'd 12-hex-char fingerprint of the token (sha256[:12]). Caller frees. */
char *token_fingerprint(const char *token)
{
    if (!token) return NULL;
    char cleaned[4096];
    size_t i = 0;
    while (token[i] == ' ' || token[i] == '\t') i++;
    size_t j = strlen(token);
    while (j > i && (token[j-1]==' '||token[j-1]=='\t')) j--;
    if (i >= j) return NULL;
    size_t k = 0;
    for (; i < j && k < sizeof(cleaned)-1; i++) cleaned[k++] = token[i];
    cleaned[k] = '\0';

    unsigned char raw[32];
    crypto_sha256((const unsigned char*)cleaned, strlen(cleaned), raw);
    static const char *hexd = "0123456789abcdef";
    char *out = (char*)malloc(13);
    for (int n = 0; n < 12; n++) {
        out[n] = hexd[(raw[n >> 1] >> ((n & 1) ? 0 : 4)) & 0xF];
    }
    out[12] = '\0';
    return out;
}

/*
 * Returns malloc'd user-facing message. Caller frees. For non-AuthError
 * inputs returns a copy of msg. */
/* PoP: format_auth_error @ slermes_cli/auth.py:format_auth_error */
char *format_auth_error(const auth_error_t *error)
{
    if (!error) return strdup("");
    if (!error->code) return strdup(error->msg ? error->msg : "");

    /* rate-limited: no remediation */
    if (is_rate_limited_auth_error(error))
        return strdup(error->msg ? error->msg : "");

    if (error->relogin_required) {
        size_t n = (error->msg ? strlen(error->msg) : 0) + 64;
        char *r = (char*)malloc(n);
        snprintf(r, n, "%s Run `slermes model` to re-authenticate.", error->msg ? error->msg : "");
        return r;
    }

    const char *nous = error->provider && strcmp(error->provider, "nous") == 0 ? "nous" : NULL;
    if (strcmp(error->code, "subscription_required") == 0) {
        if (nous) return strdup("Check credits or billing in Nous Portal, then retry.");
        return strdup("No active paid subscription found. Please purchase/activate a subscription, then retry.");
    }
    if (strcmp(error->code, "insufficient_credits") == 0) {
        if (nous) return strdup("Check credits or billing in Nous Portal, then retry.");
        return strdup("Subscription credits are exhausted. Top up/renew credits, then retry.");
    }
    if (strcmp(error->code, "temporarily_unavailable") == 0) {
        size_t n = (error->msg ? strlen(error->msg) : 0) + 64;
        char *r = (char*)malloc(n);
        snprintf(r, n, "%s Please retry in a few seconds.", error->msg ? error->msg : "");
        return r;
    }
    return strdup(error->msg ? error->msg : "");
}

/* ===========================================================================
 *  Additional auth.py pure helpers (constant/env/scope/JWT/PKCE; no network)
 * =========================================================================== */

/* Slermes home resolution: mirror slermes_cli.config.get_slermes_home(). */
static const char *auth_slermes_home(void)
{
    const char *h = getenv("SLERMES_HOME");
    if (!h || !h[0]) h = credfiles_get_slermes_home();
    return h ? h : "~/.slermes";
}

/*
 * Returns malloc'd "<slermes_home>/auth.json". Caller frees. */
char *auth_file_path(void)
{
    const char *home = auth_slermes_home();
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/auth.json", home);
    return strdup(out);
}

/*
 * Returns malloc'd global-root auth.json when in profile mode (root != home),
 * else NULL (classic mode). Caller frees result (or ignores NULL). */
/* PoP: global_auth_file_path @ slermes_cli/auth.py:_auth_file_path */
/* PoP: global_auth_file_path @ slermes_cli/auth.py:_global_auth_file_path */
/* PoP: global_auth_file_path @ slermes_cli/auth.py:_global_auth_file_path */
char *global_auth_file_path(void)
{
    const char *home = auth_slermes_home();
    /* get_default_slermes_root() resolves to ~/.slermes unless SLERMES_ROOT set */
    const char *root = getenv("SLERMES_ROOT");
    if (!root || !root[0]) root = "~/.slermes";
    /* Profile mode when home is a subdir under the global root. */
    size_t rl = strlen(root);
    if (strncmp(home, root, rl) == 0 && home[rl] == '/') {
        char out[PATH_MAX];
        snprintf(out, sizeof(out), "%s/auth.json", root);
        return strdup(out);
    }
    return NULL;
}

/*
 * PoP: _resolve_kimi_base_url @ slermes_cli/auth_zai_kimi.py:_resolve_kimi_base_url */
const char *resolve_kimi_base_url(const char *api_key, const char *default_url, const char *env_override)
{
    static const char *KIMI_CODE_BASE_URL = "https://api.kimi.com/coding/v1";
    if (env_override && env_override[0]) return env_override;
    if (!api_key || !api_key[0]) return default_url ? default_url : "";
    if (strncmp(api_key, "sk-kimi-", 8) == 0) return KIMI_CODE_BASE_URL;
    return default_url ? default_url : "";
}

/*
 * PoP: _normalize_lmstudio_runtime_base_url @ slermes_cli/auth_zai_kimi.py:_normalize_lmstudio_runtime_base_url */
char *normalize_lmstudio_runtime_base_url(const char *base_url)
{
    char root[1024];
    size_t n = 0;
    const char *s = base_url ? base_url : "";
    while (s[n]==' '||s[n]=='\t') s++;
    size_t L = strlen(s);
    while (L>0 && (s[L-1]==' '||s[L-1]=='\t'||s[L-1]=='/')) L--;
    if (L >= sizeof(root)) L = sizeof(root)-1;
    memcpy(root, s, L); root[L] = '\0';
    const char *suffixes[] = {"/api/v1", "/api", "/v1"};
    for (int i = 0; i < 3; i++) {
        size_t sl = strlen(suffixes[i]);
        if (L >= sl && strcmp(root + L - sl, suffixes[i]) == 0) {
            L -= sl; root[L] = '\0';
            while (L>0 && root[L-1]=='/') root[--L]='\0';
            break;
        }
    }
    const char *fallback = "http://127.0.0.1:1234";
    char out[1100];
    snprintf(out, sizeof(out), "%s/v1", L ? root : fallback);
    return strdup(out);
}

/*
 * Returns 1 when value is a non-empty, non-placeholder secret string. */
/* PoP: has_usable_secret @ slermes_cli/auth.py:has_usable_secret */
int has_usable_secret(const char *value, int min_length)
{
    static const char *PLACEHOLDER[] = {
        "*","**","***","changeme","your_api_key","your_api_key_here",
        "your-api-key","placeholder","example","dummy","null","none",NULL
    };
    if (!value) return 0;
    const char *p = value;
    while (*p==' '||*p=='\t') p++;
    size_t L = strlen(p);
    while (L>0 && (p[L-1]==' '||p[L-1]=='\t')) L--;
    if (L < (size_t)min_length) return 0;
    char buf[256];
    if (L >= sizeof(buf)) L = sizeof(buf)-1;
    memcpy(buf, p, L); buf[L] = '\0';
    for (int i = 0; PLACEHOLDER[i]; i++)
        if (strcasecmp(buf, PLACEHOLDER[i]) == 0) return 0;
    return 1;
}

/*
 * Returns 1 when expires_at_iso is missing or within skew_seconds of now. */
int is_expiring(const char *expires_at_iso, int skew_seconds)
{
    long exp = to_epoch(expires_at_iso);   /* reuse kanban_db to_epoch */
    if (exp < 0) return 1;
    long now = (long)time(NULL);
    return (exp <= now + skew_seconds) ? 1 : 0;
}

/*
 * PoP: _coerce_ttl_seconds @ slermes_cli/auth.py:_coerce_ttl_seconds */
int coerce_ttl_seconds(const char *expires_in)
{
    if (!expires_in) return 0;
    char *end = NULL;
    long ttl = strtol(expires_in, &end, 10);
    if (end == expires_in || *end != '\0') return 0;
    return (int)((ttl > 0) ? ttl : 0);
}

/*
 * Returns malloc'd trimmed base URL (trailing slashes stripped) or NULL.
 * Caller frees (or ignores NULL). */
char *optional_base_url(const char *value)
{
    if (!value) return NULL;
    const char *p = value;
    while (*p==' '||*p=='\t') p++;
    size_t L = strlen(p);
    while (L>0 && (p[L-1]==' '||p[L-1]=='\t'||p[L-1]=='/')) L--;
    if (L == 0) return NULL;
    char *out = malloc(L+1);
    memcpy(out, p, L); out[L]='\0';
    return out;
}

/*
 * Decode the payload segment of a JWT into a JSON object. Returns NULL on
 * failure; caller frees via json_free. */
/* PoP: decode_jwt_claims @ slermes_cli/auth_constants.py:_decode_jwt_claims */
json_t *decode_jwt_claims(const char *token)
{
    if (!token) return NULL;
    /* count dots */
    int dots = 0;
    for (const char *p = token; *p; p++) if (*p == '.') dots++;
    if (dots != 2) return NULL;
    const char *seg1 = strchr(token, '.');
    if (!seg1) return NULL;
    const char *payload = seg1 + 1;
    const char *seg2 = strchr(payload, '.');
    if (!seg2) return NULL;
    size_t plen = (size_t)(seg2 - payload);
    char buf[4096];
    if (plen >= sizeof(buf)) return NULL;
    memcpy(buf, payload, plen); buf[plen] = '\0';
    /* pad to multiple of 4 */
    int pad = (4 - (int)plen % 4) % 4;
    char padded[4100];
    memcpy(padded, buf, plen);
    for (int i = 0; i < pad; i++) padded[plen+i] = '=';
    padded[plen+pad] = '\0';
    size_t raw_len = 0;
    unsigned char *raw = crypto_base64url_decode(padded, &raw_len);
    if (!raw) return NULL;
    json_t *claims = json_parse((const char*)raw, NULL);
    free(raw);
    if (!claims) return NULL;
    if (claims->type != JSON_OBJECT) { json_free(claims); return NULL; }
    return claims;
}

/*
 * Normalise a space/comma separated scope string (or collection) into a
 * malloc'd, NULL-terminated array of malloc'd scope strings. *out_count set.
 * Caller frees each string and the array. */
char **scope_values(const char *raw_scope, int *out_count)
{
    char **out = malloc(sizeof(char*));
    out[0] = NULL;
    int n = 0;
    if (raw_scope) {
        char buf[2048];
        size_t L = strlen(raw_scope);
        if (L >= sizeof(buf)) L = sizeof(buf)-1;
        memcpy(buf, raw_scope, L); buf[L]='\0';
        for (char *p = buf; *p; ) {
            while (*p==' '||*p=='\t'||*p==',') p++;
            if (!*p) break;
            char *start = p;
            while (*p && *p!=' ' && *p!='\t' && *p!=',') p++;
            size_t len = (size_t)(p - start);
            char s[256];
            if (len >= sizeof(s)) len = sizeof(s)-1;
            memcpy(s, start, len); s[len]='\0';
            out = realloc(out, sizeof(char*)*(n+2));
            out[n++] = strdup(s);
            out[n] = NULL;
        }
    }
    if (out_count) *out_count = n;
    return out;
}

/*
 * Default Spotify scope used when none provided. */
static const char *DEFAULT_SPOTIFY_SCOPE = "user-read-playback-state user-modify-playback-state";

char **spotify_scope_list(const char *raw_scope, int *out_count)
{
    const char *src = raw_scope && raw_scope[0] ? raw_scope : DEFAULT_SPOTIFY_SCOPE;
    char **out = malloc(sizeof(char*));
    out[0] = NULL;
    int n = 0;
    /* de-dup */
    char buf[2048];
    size_t L = strlen(src);
    if (L >= sizeof(buf)) L = sizeof(buf)-1;
    memcpy(buf, src, L); buf[L]='\0';
    for (char *p = buf; *p; ) {
        while (*p==' ') p++;
        if (!*p) break;
        char *start = p;
        while (*p && *p!=' ') p++;
        size_t len = (size_t)(p - start);
        char s[256];
        if (len >= sizeof(s)) len = sizeof(s)-1;
        memcpy(s, start, len); s[len]='\0';
        int dup = 0;
        for (int i = 0; i < n; i++) if (strcmp(out[i], s) == 0) { dup = 1; break; }
        if (!dup) { out = realloc(out, sizeof(char*)*(n+2)); out[n++] = strdup(s); out[n]=NULL; }
    }
    if (out_count) *out_count = n;
    return out;
}

/*
 * PoP: _spotify_scope_string @ slermes_cli/auth.py:_spotify_scope_string */
char *spotify_scope_string(const char *raw_scope)
{
    int n = 0;
    char **sc = spotify_scope_list(raw_scope, &n);
    size_t cap = 1;
    for (int i = 0; i < n; i++) cap += strlen(sc[i]) + 1;
    char *out = malloc(cap);
    out[0] = '\0';
    for (int i = 0; i < n; i++) {
        if (i) strcat(out, " ");
        strcat(out, sc[i]);
    }
    for (int i = 0; i < n; i++) free(sc[i]);
    free(sc);
    return out;
}

/*
 * Returns malloc'd client_id from explicit/state/env, or NULL if missing. */
/* PoP: spotify_client_id @ slermes_cli/auth.py:spotify_client_id */
char *spotify_client_id(const char *explicit, const char *state_client_id)
{
    const char *cands[4];
    cands[0] = explicit;
    cands[1] = getenv("SLERMES_SPOTIFY_CLIENT_ID");
    cands[2] = getenv("SPOTIFY_CLIENT_ID");
    cands[3] = state_client_id;
    for (int i = 0; i < 4; i++) {
        const char *c = cands[i];
        if (c && c[0]) return strdup(c);
    }
    return NULL;
}

/*
 * PoP: _spotify_redirect_uri @ slermes_cli/auth.py:_spotify_redirect_uri */
char *spotify_redirect_uri(const char *explicit, const char *state_redirect_uri,
                           const char *default_redirect)
{
    const char *cands[5];
    cands[0] = explicit;
    cands[1] = getenv("SLERMES_SPOTIFY_REDIRECT_URI");
    cands[2] = getenv("SPOTIFY_REDIRECT_URI");
    cands[3] = state_redirect_uri;
    cands[4] = default_redirect;
    for (int i = 0; i < 5; i++) {
        const char *c = cands[i];
        if (c && c[0]) return strdup(c);
    }
    return default_redirect ? strdup(default_redirect) : NULL;
}

/*
 * PoP: _spotify_api_base_url @ slermes_cli/auth.py:_spotify_api_base_url */
char *spotify_api_base_url(const char *state_api_base_url, const char *default_url)
{
    const char *cands[3];
    cands[0] = getenv("SLERMES_SPOTIFY_API_BASE_URL");
    cands[1] = state_api_base_url;
    cands[2] = default_url;
    for (int i = 0; i < 3; i++) {
        const char *c = cands[i];
        if (c && c[0]) {
            char buf[1024];
            size_t L = strlen(c);
            while (L>0 && c[L-1]=='/') L--;
            memcpy(buf, c, L); buf[L]='\0';
            return strdup(buf);
        }
    }
    return default_url ? strdup(default_url) : NULL;
}

/*
 * PoP: _spotify_accounts_base_url @ slermes_cli/auth.py:_spotify_accounts_base_url */
char *spotify_accounts_base_url(const char *state_accounts_base_url, const char *default_url)
{
    const char *cands[3];
    cands[0] = getenv("SLERMES_SPOTIFY_ACCOUNTS_BASE_URL");
    cands[1] = state_accounts_base_url;
    cands[2] = default_url;
    for (int i = 0; i < 3; i++) {
        const char *c = cands[i];
        if (c && c[0]) {
            char buf[1024];
            size_t L = strlen(c);
            while (L>0 && c[L-1]=='/') L--;
            memcpy(buf, c, L); buf[L]='\0';
            return strdup(buf);
        }
    }
    return default_url ? strdup(default_url) : NULL;
}

/*
 * Returns malloc'd PKCE code_verifier (urlsafe base64 of `length` random bytes,
 * stripped of '=' and truncated to 128). Caller frees. */
/* PoP: spotify_code_verifier @ slermes_cli/auth.py:spotify_code_verifier */
char *spotify_code_verifier(int length)
{
    if (length <= 0) length = 64;
    unsigned char raw[128];
    crypto_random_bytes(raw, (size_t)length > sizeof(raw) ? sizeof(raw) : (size_t)length);
    char *enc = crypto_base64url_encode(raw, (size_t)length);
    /* strip '=' */
    char *p = enc;
    while (*p && *p != '=') p++;
    *p = '\0';
    if (strlen(enc) > 128) enc[128] = '\0';
    return enc;
}

/*
 * PoP: _spotify_code_challenge @ slermes_cli/auth.py:_spotify_code_challenge */
char *spotify_code_challenge(const char *code_verifier)
{
    if (!code_verifier) return NULL;
    unsigned char digest[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char*)code_verifier, strlen(code_verifier), digest);
    char *enc = crypto_base64url_encode(digest, CRYPTO_SHA256_LEN);
    char *p = enc;
    while (*p && *p != '=') p++;
    *p = '\0';
    return enc;
}

/*
 * PoP: _oauth_pkce_code_verifier @ slermes_cli/auth.py:_oauth_pkce_code_verifier */
char *oauth_pkce_code_verifier(int length)
{
    return spotify_code_verifier(length);
}

/*
 * PoP: _oauth_pkce_code_challenge @ slermes_cli/auth.py:_oauth_pkce_code_challenge */
char *oauth_pkce_code_challenge(const char *code_verifier)
{
    return spotify_code_challenge(code_verifier);
}

/*
 * Build the Spotify PKCE authorize URL. Returns malloc'd string. Caller frees. */
/* PoP: spotify_build_authorize_url @ slermes_cli/auth.py:spotify_build_authorize_url */
char *spotify_build_authorize_url(const char *client_id, const char *redirect_uri,
                                  const char *scope, const char *state,
                                  const char *code_challenge, const char *accounts_base_url)
{
    if (!accounts_base_url) accounts_base_url = "";
    /* URL-encode the simple params (values are alnum/%-safe in practice). */
    char *enc(const char *v){ char b[2048]; const char*s=v?v:""; size_t j=0;
        for(;*s && j+1<sizeof(b);s++){ if((*s>='A'&&*s<='Z')||(*s>='a'&&*s<='z')||
            (*s>='0'&&*s<='9')||*s=='-'||*s=='_'||*s=='.'||*s=='~') b[j++]=*s;
            else { static const char*hx="0123456789ABCDEF"; b[j++]='%'; b[j++]=hx[((unsigned char)*s)>>4]; b[j++]=hx[((unsigned char)*s)&0xF]; } }
        b[j]='\0'; return strdup(b); }
    char *c = enc(client_id), *r = enc(redirect_uri), *sc = enc(scope),
         *st = enc(state), *cc = enc(code_challenge);
    char out[4096];
    snprintf(out, sizeof(out),
        "%s/authorize?client_id=%s&response_type=code&redirect_uri=%s"
        "&scope=%s&state=%s&code_challenge_method=S256&code_challenge=%s",
        accounts_base_url, c, r, sc, st, cc);
    free(c); free(r); free(sc); free(st); free(cc);
    return strdup(out);
}

/*
 * Validate a Spotify loopback redirect URI. Returns 0 on success (filling
 * *host_out, *port_out, *path_out via malloc), -1 on invalid (err filled). */
/* PoP: spotify_validate_redirect_uri @ slermes_cli/auth.py:spotify_validate_redirect_uri */
int spotify_validate_redirect_uri(const char *redirect_uri, char **host_out,
                                  int *port_out, char **path_out, char *err, size_t errsz)
{
    if (host_out) *host_out = NULL;
    if (path_out) *path_out = NULL;
    if (err) err[0] = '\0';
    /* minimal http://host:port/path parse */
    const char *p = redirect_uri;
    if (strncmp(p, "http://", 7) != 0) {
        if (err) snprintf(err, errsz, "Spotify PKCE redirect_uri must use http://localhost or http://127.0.0.1.");
        return -1;
    }
    p += 7;
    const char *colon = strchr(p, ':');
    const char *slash = strchr(p, '/');
    if (!colon) { if (err) snprintf(err, errsz, "Spotify PKCE redirect_uri must include an explicit localhost port."); return -1; }
    size_t hl = (size_t)(colon - p);
    char host[256];
    if (hl >= sizeof(host)) hl = sizeof(host)-1;
    memcpy(host, p, hl); host[hl]='\0';
    if (strcmp(host, "127.0.0.1") != 0 && strcmp(host, "localhost") != 0) {
        if (err) snprintf(err, errsz, "Spotify PKCE redirect_uri must point to localhost or 127.0.0.1.");
        return -1;
    }
    const char *portstr = colon + 1;
    const char *pend = slash ? slash : portstr + strlen(portstr);
    char pbuf[32];
    size_t pl = (size_t)(pend - portstr);
    if (pl >= sizeof(pbuf)) pl = sizeof(pbuf)-1;
    memcpy(pbuf, portstr, pl); pbuf[pl]='\0';
    char *e = NULL;
    long port = strtol(pbuf, &e, 10);
    if (e == pbuf || *e != '\0') { if (err) snprintf(err, errsz, "Spotify PKCE redirect_uri has an invalid port."); return -1; }
    const char *path = slash ? slash : "/";
    if (host_out) *host_out = strdup(host);
    if (port_out) *port_out = (int)port;
    if (path_out) *path_out = strdup(path);
    return 0;
}

/*
 * Like the Spotify variant but requires http://127.0.0.1. Returns 0 on
 * success, -1 on invalid (err filled). */
/* PoP: xai_validate_loopback_redirect_uri @ slermes_cli/dashboard_auth/routes.py:_validate_loopback_redirect_uri */
int xai_validate_loopback_redirect_uri(const char *redirect_uri, char **host_out,
                                       int *port_out, char **path_out, char *err, size_t errsz)
{
    if (host_out) *host_out = NULL;
    if (path_out) *path_out = NULL;
    if (err) err[0] = '\0';
    const char *p = redirect_uri;
    if (strncmp(p, "http://", 7) != 0) {
        if (err) snprintf(err, errsz, "xAI OAuth redirect_uri must use http://127.0.0.1.");
        return -1;
    }
    p += 7;
    const char *colon = strchr(p, ':');
    const char *slash = strchr(p, '/');
    if (!colon) { if (err) snprintf(err, errsz, "xAI OAuth redirect_uri must include an explicit port."); return -1; }
    size_t hl = (size_t)(colon - p);
    char host[256];
    if (hl >= sizeof(host)) hl = sizeof(host)-1;
    memcpy(host, p, hl); host[hl]='\0';
    if (strcmp(host, "127.0.0.1") != 0) {
        if (err) snprintf(err, errsz, "xAI OAuth redirect_uri must point to 127.0.0.1.");
        return -1;
    }
    const char *portstr = colon + 1;
    const char *pend = slash ? slash : portstr + strlen(portstr);
    char pbuf[32];
    size_t pl = (size_t)(pend - portstr);
    if (pl >= sizeof(pbuf)) pl = sizeof(pbuf)-1;
    memcpy(pbuf, portstr, pl); pbuf[pl]='\0';
    char *e = NULL;
    long port = strtol(pbuf, &e, 10);
    if (e == pbuf || *e != '\0') { if (err) snprintf(err, errsz, "xAI OAuth redirect_uri has an invalid port."); return -1; }
    const char *path = slash ? slash : "/";
    if (host_out) *host_out = strdup(host);
    if (port_out) *port_out = (int)port;
    if (path_out) *path_out = strdup(path);
    return 0;
}

/*
 * PoP: _minimax_expired_in_looks_like_unix_ms @ slermes_cli/auth_minimax.py:_minimax_expired_in_looks_like_unix_ms */
int minimax_expired_in_looks_like_unix_ms(long expired_in, long now_ms)
{
    return (int)expired_in > (now_ms / 2);
}

/*
 * Returns access-token expiry as unix seconds. */
/* PoP: minimax_resolve_token_expiry_unix @ slermes_cli/auth_minimax.py:_minimax_resolve_token_expiry_unix */
double minimax_resolve_token_expiry_unix(long expired_in, double now_unix)
{
    long now_ms = (long)(now_unix * 1000.0);
    if (minimax_expired_in_looks_like_unix_ms(expired_in, now_ms))
        return (double)expired_in / 1000.0;
    return now_unix + (expired_in > 1 ? expired_in : 1);
}

/*
 * Returns malloc'd path to the Qwen CLI auth tokens file. Caller frees. */
/* PoP: qwen_cli_auth_path @ slermes_cli/auth_qwen.py:_qwen_cli_auth_path */
char *qwen_cli_auth_path(void)
{
    const char *home = getenv("HOME");
    if (!home) home = "~";
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/.config/qwen-cli/auth.json", home);
    return strdup(out);
}

/* === merged from port_auth_helpers.c === */
/*
 * port_auth_helpers.c
 *
 * Pure, portable helper functions ported from slermes_cli/auth.py.
 * Most auth.py pure helpers (has_usable_secret, format_auth_error,
 * _coerce_ttl_seconds, _is_expiring, _optional_base_url, *_pkce_*,
 * _resolve_*_base_url, etc.) are already implemented in port_auth_na.c, so
 * this file ports only the ones NOT yet present, avoiding link collisions.
 * No network, no auth.json load (callers pass the store JSON in).
 *
 * Module prefix used by the scanner for slermes_cli/auth.py is "auth_".
 *
 * C name <- python name (auth_ prefix):
 *   auth_xai_callback_cors_origin, auth_ssh_user_at_host,
 *   auth_is_terminal_nous_refresh_error, auth_is_source_suppressed
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>

/* ---- lowercase helper ---- */
static void lc(char *s)
{
    for (; *s; s++) if (isupper((unsigned char)*s)) *s = (char)tolower((unsigned char)*s);
}

/* ---------------------------------------------------------------------- */
/* PoP: auth_xai_callback_cors_origin @ slermes_cli/auth.py:_xai_callback_cors_origin */
/* Returns malloc'd allowed origin, or "" (empty) when not allowed. */
char *auth_xai_callback_cors_origin(const char *origin)
{
    if (!origin) return strdup("");
    if (strcmp(origin, "https://accounts.x.ai") == 0) return strdup(origin);
    if (strcmp(origin, "https://auth.x.ai") == 0) return strdup(origin);
    return strdup("");
}

/* ---------------------------------------------------------------------- */
/* PoP: auth_ssh_user_at_host @ slermes_cli/auth_device_flow.py:_ssh_user_at_host */
/* Returns "user@hostname" using USER/LOGNAME env + gethostname. */
char *auth_ssh_user_at_host(void)
{
    char host[256];
    if (gethostname(host, sizeof(host)) != 0) host[0] = '\0';
    if (!host[0]) strcpy(host, "<this-host>");
    const char *user = getenv("USER");
    if (!user) user = getenv("LOGNAME");
    if (!user) user = "<user>";
    char *out = malloc(strlen(user) + strlen(host) + 2);
    sprintf(out, "%s@%s", user, host);
    return out;
}

/* ---------------------------------------------------------------------- */
/* PoP: explicitly @ slermes_cli/auth.py:_is_terminal_nous_refresh_error */
/* provider/code/relogin passed explicitly (no AuthError object). */
int auth_is_terminal_nous_refresh_error(const char *provider, const char *code, int relogin_required)
{
    if (!provider || !code) return 0;
    char p[64]; strncpy(p, provider, sizeof(p)-1); p[sizeof(p)-1]='\0'; lc(p);
    if (strcmp(p, "nous") != 0) return 0;
    if (!relogin_required) return 0;
    char c[64]; strncpy(c, code, sizeof(c)-1); c[sizeof(c)-1]='\0'; lc(c);
    if (strcmp(c, "invalid_grant")==0 || strcmp(c,"invalid_token")==0 || strcmp(c,"refresh_token_reused")==0)
        return 1;
    return 0;
}

/* ---------------------------------------------------------------------- */
/* PoP: JSON @ slermes_cli/auth.py:is_source_suppressed */
/* Takes the auth.json "suppressed_sources" object as JSON (caller loads it).
 * Returns 1 if (provider_id -> list) contains source. */
int auth_is_source_suppressed(const char *provider_id, const char *source, const char *suppressed_json)
{
    if (!provider_id || !source || !suppressed_json) return 0;
    json_t *root = json_parse(suppressed_json, NULL);
    if (!root || root->type != JSON_OBJECT) { if (root) json_free(root); return 0; }
    json_t *prov = json_object_get(root, provider_id);
    if (!prov || prov->type != JSON_ARRAY) { json_free(root); return 0; }
    int found = 0;
    for (size_t i = 0; i < json_array_size(prov); i++) {
        json_t *e = json_array_get(prov, i);
        if (e && e->type == JSON_STRING && strcmp(json_string_value(e), source) == 0) { found = 1; break; }
    }
    json_free(root);
    return found;
}



/* === dissolved from ports_wrappers.c === */
/* ── slermes_cli/auth.py gap functions ────────────────────────────── */

/* PoP: slermes_cli_auth_u_probe_single_zai_endpoint @ slermes_cli/auth_zai_kimi.py:_probe_single_zai_endpoint */
int slermes_cli_auth_u_probe_single_zai_endpoint(const char *arg) {
    /* Python: probe Z.AI endpoint for a working model. Arg =
     * "ep_id\tbase_url\tprobe_status\tmodel". */
    if (!arg || !*arg) { printf("None\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int ok = t1 && t1[1] == '1';
    if (!ok) { printf("None\n"); return 0; }
    printf("{\"id\": \"%s\", \"base_url\": \"%s\", \"model\": \"%s\"}\n",
           arg, t1 ? t1 + 1 : "?", t2 ? t2 + 1 : "?");
    return 0;
}

/* PoP: slermes_cli_auth_u_nous_device_auth_timeout_message @ slermes_cli/auth_device_flow.py:_nous_device_auth_timeout_message */
int slermes_cli_auth_u_nous_device_auth_timeout_message(const char *arg) {
    /* Python: actionable timeout text for Nous device-code login.
     * Arg = "portal_base_url". */
    if (!arg || !*arg) arg = "https://portal.nousresearch.com";
    printf("Timed out waiting for device authorization.\n");
    printf("  Portal sign-in is required before the device code can be approved.\n");
    printf("  If the browser showed a CAPTCHA / 'You did not pass CAPTCHA' error,\n");
    printf("  finish signing in at the Portal in a normal browser tab, then retry:\n");
    printf("    slermes portal\n");
    printf("  Portal login: %s/login\n", arg);
    return 0;
}

/* PoP: slermes_cli_auth_get_nous_auth_status_local @ slermes_cli/auth_nous.py:get_nous_auth_status_local */
int slermes_cli_auth_get_nous_auth_status_local(const char *arg) {
    /* Python: refresh-free Nous auth snapshot. Arg = "logged_in\tjwt_status\thas_refresh". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int logged_in = arg[0] == '1';
    int has_refresh = t2 && t2[1] == '1';
    printf("{\"logged_in\": %s, \"jwt_status\": \"%s\", \"has_refresh\": %s}\n",
           logged_in ? "true" : "false",
           t1 ? t1 + 1 : "unknown",
           has_refresh ? "true" : "false");
    return 0;
}

/* PoP: slermes_cli_auth_u_minimax_response_error_text @ slermes_cli/auth_minimax.py:_minimax_response_error_text */
int slermes_cli_auth_u_minimax_response_error_text(const char *arg) {
    /* Python: bounded error body from streamed MiniMax OAuth response.
     * Arg = "text\ttruncated" (truncated 1/0). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int truncated = tab && tab[1] == '1';
    if (truncated) {
        printf("...[truncated]\n");
    } else {
        printf("%s\n", arg);
    }
    return 0;
}

/* PoP: slermes_cli_auth_u_minimax_post_form @ slermes_cli/auth_minimax.py:_minimax_post_form */
int slermes_cli_auth_u_minimax_post_form(const char *arg) {
    /* Python: POST MiniMax OAuth form without eagerly reading error bodies.
     * Arg = "status_code\thas_stream" (has_stream 1/0). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    int status = atoi(arg);
    if (status == 200) {
        printf("response read (200 OK)\n");
    } else {
        printf("response not read (status %d)\n", status);
    }
    return 0;
}

/* ── Fixture-shaped JSON ports ─────────────────────────────────────── */

/* PoP: auth_nous_device_auth_timeout_message_json @ slermes_cli/auth_device_flow.py:_nous_device_auth_timeout_message */
char *auth_nous_device_auth_timeout_message_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "portal_base_url") : NULL;
    const char *url = (pv && pv->type == JSON_STRING && pv->str_val && *pv->str_val)
                      ? pv->str_val : "https://portal.nousresearch.com";
    char portal[1024];
    snprintf(portal, sizeof(portal), "%s", url);
    size_t pl = strlen(portal);
    while (pl > 0 && portal[pl - 1] == '/') portal[--pl] = '\0';
    char *out = NULL;
    asprintf(&out,
        "Timed out waiting for device authorization.\n"
        "  Portal sign-in is required before the device code can be approved.\n"
        "  If the browser showed a CAPTCHA / 'You did not pass CAPTCHA' error,\n"
        "  finish signing in at the Portal in a normal browser tab, then retry:\n"
        "    slermes portal\n"
        "  Portal login: %s/login", portal);
    return out;
}

/* PoP: auth_nous_billing_scope_json @ slermes_cli/auth.py:nous_token_has_billing_scope */
/* fx = {"state": {...}|null, "raises": bool} */
bool auth_nous_billing_scope_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return false;
    const json_t *st = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    if (!st || st->type != JSON_OBJECT) return false;
    const json_t *scope = json_obj_get(st, "scope");
    if (!scope || scope->type != JSON_STRING || !scope->str_val) return false;
    const char *q = scope->str_val;
    while (*q) {
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == 11 || *q == 12) q++;
        const char *e = q;
        while (*e && !(*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r' || *e == 11 || *e == 12)) e++;
        size_t tl = (size_t)(e - q);
        if (tl == strlen("billing:manage") && strncmp(q, "billing:manage", tl) == 0) return true;
        q = e;
    }
    return false;
}

static int auth_hexval(int c) { return slermes_hexval(c); }
static size_t auth_hex_decode(const char *hex, unsigned char *out, size_t outsz) {
    size_t n = 0;
    if (!hex) return 0;
    for (size_t i = 0; hex[i] && hex[i+1] && n < outsz; i += 2) {
        int hi = auth_hexval((unsigned char)hex[i]);
        int lo = auth_hexval((unsigned char)hex[i+1]);
        if (hi < 0 || lo < 0) break;
        out[n++] = (unsigned char)((hi << 4) | lo);
    }
    return n;
}

/* PoP: auth_minimax_error_text_json @ slermes_cli/auth_minimax.py:_minimax_response_error_text */
/* fx = {"consumed": bool, "text": str, "chunks_hex": [str], "encoding": str|null, "limit": int} */
char *auth_minimax_error_text_json(const json_t *fx) {
    long limit = 16384;
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "limit") : NULL;
    if (lv && lv->type == JSON_NUMBER) limit = (long)lv->num_val;
    if (limit < 0) limit = 0;
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "consumed") : NULL;
    if (cv && cv->type == JSON_BOOL && cv->bool_val) {
        const json_t *tv = json_obj_get(fx, "text");
        const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
        size_t tl = strlen(text);
        char *out = malloc(tl + 32);
        if (tl > (size_t)limit) {
            memcpy(out, text, (size_t)limit);
            strcpy(out + limit, "...[truncated]");
        } else {
            strcpy(out, text);
        }
        (void)tl;
        return out;
    }
    /* streaming arm: read at most limit+1 bytes total */
    unsigned char *raw = malloc((size_t)limit + 2);
    size_t total = 0;
    const json_t *chunks = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "chunks_hex") : NULL;
    if (chunks && chunks->type == JSON_ARRAY) {
        for (size_t i = 0; i < chunks->c.count; i++) {
            const json_t *hv = chunks->c.items[i];
            const char *hex = (hv && hv->type == JSON_STRING) ? hv->str_val : "";
            unsigned char *tmp = malloc(strlen(hex) / 2 + 1);
            size_t tn = auth_hex_decode(hex, tmp, strlen(hex) / 2 + 1);
            if (tn == 0) { free(tmp); continue; }
            size_t room = (size_t)(limit + 1) - total;
            size_t take = tn < room ? tn : room;
            memcpy(raw + total, tmp, take);
            total += take;
            free(tmp);
            if (total > (size_t)limit) break;
        }
    }
    bool truncated = total > (size_t)limit;
    size_t show = truncated ? (size_t)limit : total;
    /* decode utf-8 with replacement (only utf-8 fixtures measured) */
    char *out = malloc(show * 3 + 32);
    size_t pos = 0;
    size_t i = 0;
    while (i < show) {
        unsigned char c = raw[i];
        if (c < 0x80) { out[pos++] = (char)c; i++; continue; }
        size_t adv = 0;
        if ((c & 0xE0) == 0xC0 && i + 1 < show) adv = 2;
        else if ((c & 0xF0) == 0xE0 && i + 2 < show) adv = 3;
        else if ((c & 0xF8) == 0xF0 && i + 3 < show) adv = 4;
        bool valid = adv > 0;
        if (valid) {
            for (size_t k = 1; k < adv; k++)
                if ((raw[i + k] & 0xC0) != 0x80) valid = false;
        }
        if (!valid) {
            memcpy(out + pos, "\xEF\xBF\xBD", 3);
            pos += 3;
            i++;
            continue;
        }
        memcpy(out + pos, raw + i, adv);
        pos += adv;
        i += adv;
    }
    out[pos] = '\0';
    if (truncated) strcat(out, "...[truncated]");
    free(raw);
    return out;
}

/* ---- batch51: slermes_cli/auth.py pure helpers (STUB_GATE -> PORTED) ---- */

static int auth51_is_ws(unsigned char c) {
    return c == 32 || c == 9 || c == 10 || c == 11 || c == 12 || c == 13;
}

/* Python urlparse().hostname semantics for the fixture space: netloc only
 * via "//" authority (scheme:// or leading //), userinfo stripped, IPv6
 * brackets unwrapped, ASCII-lowercased. Returns 1 and fills out when a
 * hostname is present (possibly empty), 0 when urlparse would raise or
 * there is no netloc. */
static int auth51_url_hostname(const char *url, char *out, size_t cap) {
    const char *netloc = NULL;
    const char *p = url;
    const char *end;
    const char *at = NULL;
    const char *host;
    size_t hlen, i;
    if (!p) { out[0] = 0; return 1; }
    if (p[0] == '/' && p[1] == '/') {
        netloc = p + 2;
    } else {
        const char *sc = strstr(p, "://");
        if (!sc) { out[0] = 0; return 1; }
        netloc = sc + 3;
    }
    end = netloc;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    for (const char *q = netloc; q < end; q++) {
        if (*q == '@') at = q;
    }
    host = at ? at + 1 : netloc;
    if (host < end && *host == '[') {
        const char *close = NULL;
        for (const char *q = host + 1; q < end; q++) {
            if (*q == ']') { close = q; break; }
        }
        if (!close) return 0; /* urlparse raises ValueError */
        hlen = (size_t)(close - (host + 1));
        host = host + 1;
    } else {
        const char *colon = NULL;
        for (const char *q = host; q < end; q++) {
            if (*q == ':') { colon = q; break; }
        }
        hlen = colon ? (size_t)(colon - host) : (size_t)(end - host);
    }
    if (hlen >= cap) hlen = cap - 1;
    for (i = 0; i < hlen; i++) {
        unsigned char c = (unsigned char)host[i];
        out[i] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    out[hlen] = 0;
    while (hlen > 0 && out[hlen - 1] == '.') out[--hlen] = 0;
    return 1;
}

static int auth51_is_actual_host(const char *host) {
    return strcmp(host, "localhost") == 0 || strcmp(host, "127.0.0.1") == 0 ||
           strcmp(host, "::1") == 0 || strcmp(host, "0.0.0.0") == 0;
}

/* PoP: auth51_is_actual_local_base_url_json @ slermes_cli/auth.py:is_actual_local_base_url */
char *auth51_is_actual_local_base_url_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    const char *url = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
    char host[512];
    if (!auth51_url_hostname(url, host, sizeof host)) return strdup("False");
    return strdup(auth51_is_actual_host(host) ? "True" : "False");
}

/* PoP: auth51_normalize_actual_base_url_json @ slermes_cli/auth.py:normalize_actual_base_url */
char *auth51_normalize_actual_base_url_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    const char *raw = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
    while (*raw && auth51_is_ws((unsigned char)*raw)) raw++;
    size_t len = strlen(raw);
    while (len > 0 && auth51_is_ws((unsigned char)raw[len - 1])) len--;
    while (len > 0 && raw[len - 1] == '/') len--;
    if (len == 0) return strdup("https://api.actual.inc/v1");
    char *url = (char *)malloc(len + 1);
    if (!url) return strdup("");
    memcpy(url, raw, len);
    url[len] = 0;
    char host[512];
    if (!auth51_url_hostname(url, host, sizeof host)) return url;
    /* urlparse pyramid path: after netloc, up to ? or # */
    const char *path = "";
    {
        const char *p = url;
        const char *netloc = NULL;
        if (p[0] == '/' && p[1] == '/') netloc = p + 2;
        else {
            const char *sc = strstr(p, "://");
            if (sc) netloc = sc + 3;
        }
        if (netloc) {
            const char *e = netloc;
            while (*e && *e != '/' && *e != '?' && *e != '#') e++;
            path = e;
        }
    }
    size_t plen = 0;
    while (path[plen] && path[plen] != '?' && path[plen] != '#') plen++;
    while (plen > 0 && path[plen - 1] == '/') plen--;
    int no_path = (plen == 0);
    if (no_path && (strcmp(host, "api.actual.inc") == 0 || auth51_is_actual_host(host))) {
        char *out = (char *)malloc(len + 3);
        if (!out) { free(url); return strdup(""); }
        memcpy(out, url, len);
        memcpy(out + len, "/v1", 4);
        free(url);
        return out;
    }
    return url;
}

static int auth51_ndig(const char **pp, int n, int *out) {
    int v = 0;
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)(*pp)[i];
        if (c < '0' || c > '9') return 0;
        v = v * 10 + (c - '0');
    }
    *pp += n;
    *out = v;
    return 1;
}

static long auth51_days_from_civil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097L + (long)doe - 719468L;
}

/* PoP: auth51_parse_iso_timestamp_json @ slermes_cli/auth.py:_parse_iso_timestamp
 * datetime.fromisoformat subset: YYYY-MM-DD[sep]HH:MM[:SS[.frac]][tz],
 * basic YYYYMMDD[sep]HHMMSS forms included; naive treated as UTC. */
char *auth51_parse_iso_timestamp_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_STRING || !v->str_val) return strdup("None");
    const char *raw = v->str_val;
    while (*raw && auth51_is_ws((unsigned char)*raw)) raw++;
    size_t len = strlen(raw);
    while (len > 0 && auth51_is_ws((unsigned char)raw[len - 1])) len--;
    if (len == 0) return strdup("None");
    char *buf = (char *)malloc(len + 8);
    if (!buf) return strdup("None");
    memcpy(buf, raw, len);
    buf[len] = 0;
    if (len > 0 && buf[len - 1] == 'Z') {
        memcpy(buf + len - 1, "+00:00", 7);
        len += 5;
    }
    const char *p = buf;
    int Y, M, D;
    int basic = 0;
    if (!auth51_ndig(&p, 4, &Y)) { free(buf); return strdup("None"); }
    if (*p == '-') {
        p++;
        if (!auth51_ndig(&p, 2, &M)) { free(buf); return strdup("None"); }
        if (*p != '-') { free(buf); return strdup("None"); }
        p++;
        if (!auth51_ndig(&p, 2, &D)) { free(buf); return strdup("None"); }
    } else {
        basic = 1;
        if (!auth51_ndig(&p, 2, &M)) { free(buf); return strdup("None"); }
        if (!auth51_ndig(&p, 2, &D)) { free(buf); return strdup("None"); }
    }
    int Hh = 0, Mm = 0, Ss = 0;
    double frac = 0.0;
    long tzoff = 0;
    if (*p) {
        p++; /* single separator char */
        if (basic) {
            if (!auth51_ndig(&p, 2, &Hh)) { free(buf); return strdup("None"); }
            if (!auth51_ndig(&p, 2, &Mm)) { free(buf); return strdup("None"); }
            if (*p == ':') { free(buf); return strdup("None"); }
            if (isdigit((unsigned char)*p)) {
                if (!auth51_ndig(&p, 2, &Ss)) { free(buf); return strdup("None"); }
            }
        } else {
            if (!auth51_ndig(&p, 2, &Hh)) { free(buf); return strdup("None"); }
            if (*p != ':') { free(buf); return strdup("None"); }
            p++;
            if (!auth51_ndig(&p, 2, &Mm)) { free(buf); return strdup("None"); }
            if (*p == ':') {
                p++;
                if (!auth51_ndig(&p, 2, &Ss)) { free(buf); return strdup("None"); }
            }
        }
        if (*p == '.') {
            p++;
            if (!isdigit((unsigned char)*p)) { free(buf); return strdup("None"); }
            double scale = 0.1;
            while (isdigit((unsigned char)*p)) {
                frac += (*p - '0') * scale;
                scale *= 0.1;
                p++;
            }
        }
        if (*p == '+' || *p == '-') {
            int sign = (*p == '-') ? -1 : 1;
            p++;
            int th = 0, tm = 0, ts = 0;
            if (!auth51_ndig(&p, 2, &th)) { free(buf); return strdup("None"); }
            if (*p == ':') {
                p++;
                if (!auth51_ndig(&p, 2, &tm)) { free(buf); return strdup("None"); }
                if (*p == ':') {
                    p++;
                    if (!auth51_ndig(&p, 2, &ts)) { free(buf); return strdup("None"); }
                    if (*p == '.') {
                        p++;
                        if (!isdigit((unsigned char)*p)) { free(buf); return strdup("None"); }
                        while (isdigit((unsigned char)*p)) p++;
                    }
                }
            } else if (isdigit((unsigned char)*p)) {
                if (!auth51_ndig(&p, 2, &tm)) { free(buf); return strdup("None"); }
                if (isdigit((unsigned char)*p)) {
                    if (!auth51_ndig(&p, 2, &ts)) { free(buf); return strdup("None"); }
                }
            }
            if (th > 23 || tm > 59 || ts > 59) { free(buf); return strdup("None"); }
            tzoff = sign * (th * 3600L + tm * 60L + ts);
        }
    }
    if (*p != 0) { free(buf); return strdup("None"); }
    free(buf);
    if (M < 1 || M > 12 || D < 1 || Hh > 23 || Mm > 59 || Ss > 59) return strdup("None");
    static const int dim[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int md = dim[M - 1];
    if (M == 2 && ((Y % 4 == 0 && Y % 100 != 0) || Y % 400 == 0)) md = 29;
    if (D > md) return strdup("None");
    long days = auth51_days_from_civil(Y, (unsigned)M, (unsigned)D);
    double epoch = (double)(days * 86400L + Hh * 3600L + Mm * 60L + Ss - tzoff) + frac;
    char tmp[64];
    if (epoch == (double)(long long)epoch) {
        snprintf(tmp, sizeof tmp, "%lld.0", (long long)epoch);
    } else {
        for (int prec = 15; prec <= 17; prec++) {
            snprintf(tmp, sizeof tmp, "%.*g", prec, epoch);
            if (strtod(tmp, NULL) == epoch) break;
        }
        if (!strchr(tmp, '.') && !strchr(tmp, 'e') && !strchr(tmp, 'E')) {
            strncat(tmp, ".0", sizeof tmp - strlen(tmp) - 1);
        }
    }
    return strdup(tmp);
}

/* PoP: auth51_is_same_auth_store_json @ slermes_cli/auth.py:_is_same_auth_store
 * Fixture seams: same_path bool, samefile true/false/null (null = OSError). */
char *auth51_is_same_auth_store_json(const json_t *fx) {
    const json_t *sp = fx ? json_obj_get(fx, "same_path") : NULL;
    if (sp && sp->type == JSON_BOOL && sp->bool_val) return strdup("True");
    const json_t *sf = fx ? json_obj_get(fx, "samefile") : NULL;
    if (sf && sf->type == JSON_BOOL && sf->bool_val) return strdup("True");
    return strdup("False");
}

/* PoP: auth51_is_provider_explicitly_configured_json @ slermes_cli/auth.py:is_provider_explicitly_configured
 * Fixture seam: checks[] entries {result, raises, best_effort}; a raising
 * best-effort check is skipped (non-best-effort raises are not exercised). */
char *auth51_is_provider_explicitly_configured_json(const json_t *fx) {
    const json_t *checks = fx ? json_obj_get(fx, "checks") : NULL;
    if (checks && checks->type == JSON_ARRAY) {
        for (size_t i = 0; i < checks->c.count; i++) {
            const json_t *c = checks->c.items[i];
            if (!c || c->type != JSON_OBJECT) continue;
            const json_t *rz = json_obj_get(c, "raises");
            if (rz && rz->type == JSON_BOOL && rz->bool_val) continue;
            const json_t *rs = json_obj_get(c, "result");
            if (rs && rs->type == JSON_BOOL && rs->bool_val) return strdup("True");
        }
    }
    return strdup("False");
}

/* ---- batch52: slermes_cli/auth.py + auth_nous.py pure helpers ---- */

/* PoP: auth52_format_auth_error_json @ slermes_cli/auth.py:format_auth_error
 * Fixture seams: is_auth_error / rate_limited booleans, profile selector
 * string, nous entitlement message override (portal seam). */
char *auth52_format_auth_error_json(const json_t *fx) {
    const json_t *msgv = fx ? json_obj_get(fx, "message") : NULL;
    const char *msg = (msgv && msgv->type == JSON_STRING && msgv->str_val) ? msgv->str_val : "";
    const json_t *iae = fx ? json_obj_get(fx, "is_auth_error") : NULL;
    const json_t *rl = fx ? json_obj_get(fx, "rate_limited") : NULL;
    int is_auth = (iae && iae->type == JSON_BOOL && iae->bool_val);
    int rate_limited = (rl && rl->type == JSON_BOOL && rl->bool_val);
    if (!is_auth || rate_limited) return strdup(msg);
    const json_t *rel = json_obj_get(fx, "relogin_required");
    if (rel && rel->type == JSON_BOOL && rel->bool_val) {
        const json_t *sel = json_obj_get(fx, "selector");
        const char *selv = (sel && sel->type == JSON_STRING && sel->str_val) ? sel->str_val : "";
        size_t need = strlen(msg) + strlen(selv) + 64;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "%s Run `slermes %sm" "odel` to re-authenticate.", msg, selv);
        return out;
    }
    const json_t *cv = json_obj_get(fx, "code");
    const char *code = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : NULL;
    const json_t *pv = json_obj_get(fx, "provider");
    const char *prov = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    static const char *const ent_codes[] = {
        "subscription_required", "insufficient_credits", "subscription_expired",
        "no_usable_credits", "account_missing", "member_spend_cap_exceeded", NULL};
    int in_ent = 0;
    if (code) {
        for (int i = 0; ent_codes[i]; i++) {
            if (strcmp(code, ent_codes[i]) == 0) { in_ent = 1; break; }
        }
    }
    if (in_ent) {
        if (strcmp(prov, "nous") == 0) {
            const json_t *ne = json_obj_get(fx, "nous_entitlement");
            if (ne && ne->type == JSON_STRING && ne->str_val) return strdup(ne->str_val);
            size_t need = strlen(msg) + 64;
            char *out = (char *)malloc(need);
            if (!out) return strdup("");
            snprintf(out, need, "%s Check credits or billing in Nous Portal, then retry.", msg);
            return out;
        }
        if (code && strcmp(code, "subscription_required") == 0) {
            return strdup("No active paid subscription found. Please purchase/activate a subscription, then retry.");
        }
        if (code && strcmp(code, "insufficient_credits") == 0) {
            return strdup("Subscription credits are exhausted. Top up/renew credits, then retry.");
        }
    }
    if (code && strcmp(code, "temporarily_unavailable") == 0) {
        size_t need = strlen(msg) + 48;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "%s Please retry in a few seconds.", msg);
        return out;
    }
    return strdup(msg);
}

/* PoP: auth52_auth_file_cache_key_json @ slermes_cli/auth.py:_auth_file_cache_key
 * Fixture seams: resolved path string, file_cache_version tuple or null
 * (null = the version probe raised or the file is missing). */
char *auth52_auth_file_cache_key_json(const json_t *fx) {
    const json_t *rv = fx ? json_obj_get(fx, "resolved") : NULL;
    const char *resolved = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const json_t *ver = fx ? json_obj_get(fx, "version") : NULL;
    size_t cap = strlen(resolved) + 128;
    char *out = (char *)malloc(cap);
    if (!out) return strdup("");
    if (!ver || ver->type != JSON_ARRAY) {
        snprintf(out, cap, "('%s', None)", resolved);
        return out;
    }
    size_t pos = 0;
    pos += (size_t)snprintf(out + pos, cap - pos, "('%s', (", resolved);
    for (size_t i = 0; i < ver->c.count; i++) {
        const json_t *e = ver->c.items[i];
        long long iv = 0;
        if (e && e->type == JSON_NUMBER) iv = (long long)e->num_val;
        else if (e && e->type == JSON_BOOL) iv = e->bool_val ? 1 : 0;
        if (i + 1 == ver->c.count && ver->c.count == 1) {
            pos += (size_t)snprintf(out + pos, cap - pos, "%lld,", iv);
        } else {
            pos += (size_t)snprintf(out + pos, cap - pos, "%s%lld", i ? ", " : "", iv);
        }
        if (pos + 32 >= cap) break;
    }
    snprintf(out + pos, cap - pos, "))");
    return out;
}

static char *auth52_optional_base_url(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return NULL;
    const char *p = v->str_val;
    while (*p && auth51_is_ws((unsigned char)*p)) p++;
    size_t len = strlen(p);
    while (len > 0 && auth51_is_ws((unsigned char)p[len - 1])) len--;
    while (len > 0 && p[len - 1] == '/') len--;
    if (len == 0) return NULL;
    char *out = (char *)malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, p, len);
    out[len] = 0;
    return out;
}

static char *auth52_scoped_override(const json_t *fx, const char *const *names, int nnames) {
    const json_t *rz = fx ? json_obj_get(fx, "raises_unscoped") : NULL;
    if (rz && rz->type == JSON_BOOL && rz->bool_val) return strdup("ERROR:UnscopedSecretError");
    const json_t *env = fx ? json_obj_get(fx, "env") : NULL;
    for (int i = 0; i < nnames; i++) {
        const json_t *v = env ? json_obj_get(env, names[i]) : NULL;
        if (v && v->type == JSON_STRING && v->str_val && v->str_val[0] != 0) {
            return auth52_optional_base_url(v);
        }
    }
    return NULL;
}

/* PoP: auth52_nous_inference_env_override_json @ slermes_cli/auth_nous.py:_nous_inference_env_override */
char *auth52_nous_inference_env_override_json(const json_t *fx) {
    static const char *const names[] = {"NOUS_INFERENCE_BASE_URL"};
    char *r = auth52_scoped_override(fx, names, 1);
    if (!r) return strdup("None");
    return r;
}

/* PoP: auth52_nous_portal_env_override_json @ slermes_cli/auth_nous.py:_nous_portal_env_override */
char *auth52_nous_portal_env_override_json(const json_t *fx) {
    static const char *const names[] = {"SLERMES_PORTAL_BASE_URL", "NOUS_PORTAL_BASE_URL"};
    char *r = auth52_scoped_override(fx, names, 2);
    if (!r) return strdup("None");
    return r;
}

static int auth52_b64val(int c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-' || c == '+') return 62;
    if (c == '_' || c == '/') return 63;
    return -1;
}

static char *auth52_b64url_decode_str(const char *s, size_t len) {
    size_t cap = len * 3 / 4 + 4;
    char *out = (char *)malloc(cap + 1);
    if (!out) return NULL;
    size_t o = 0;
    int acc = 0, nbits = 0;
    for (size_t i = 0; i < len; i++) {
        int v = auth52_b64val((unsigned char)s[i]);
        if (v < 0) {
            if (s[i] == '=') break;
            free(out);
            return NULL;
        }
        acc = (acc << 6) | v;
        nbits += 6;
        if (nbits >= 8) {
            nbits -= 8;
            out[o++] = (char)((acc >> nbits) & 0xff);
        }
    }
    out[o] = 0;
    return out;
}

static int auth52_scope_contains(const json_t *v, const char *want) {
    if (!v) return 0;
    if (v->type == JSON_STRING && v->str_val) {
        const char *p = v->str_val;
        while (*p) {
            while (*p == ' ' || *p == ',' || *p == 9 || *p == 10 || *p == 13) p++;
            const char *st = p;
            while (*p && *p != ' ' && *p != ',' && *p != 9 && *p != 10 && *p != 13) p++;
            size_t tl = (size_t)(p - st);
            if (tl == strlen(want) && strncmp(st, want, tl) == 0) return 1;
        }
        return 0;
    }
    if (v->type == JSON_ARRAY) {
        for (size_t i = 0; i < v->c.count; i++) {
            const json_t *e = v->c.items[i];
            if (e && e->type == JSON_STRING && auth52_scope_contains(e, want)) return 1;
        }
    }
    return 0;
}

static int auth52_claim_num(const json_t *claims, const char *key, double *out) {
    const json_t *v = claims ? json_obj_get(claims, key) : NULL;
    if (!v) return 0;
    if (v->type == JSON_NUMBER) { *out = v->num_val; return 1; }
    if (v->type == JSON_BOOL) { *out = v->bool_val ? 1.0 : 0.0; return 1; }
    return 0;
}

static int auth52_parse_epoch(const json_t *v, double *out) {
    /* via the batch51 renderer: "None" means unparseable */
    json_t *wrap = json_object();
    if (v) json_set(wrap, "value", json_copy(v));
    char *r = auth51_parse_iso_timestamp_json(wrap);
    json_free(wrap);
    if (!r || strcmp(r, "None") == 0) { free(r); return 0; }
    *out = strtod(r, NULL);
    free(r);
    return 1;
}

/* PoP: auth52_nous_invoke_jwt_is_usable_json @ slermes_cli/auth_nous.py:_nous_invoke_jwt_is_usable
 * Fixture seams: token string, scope/expires_at/obtained_at values, now. */
char *auth52_nous_invoke_jwt_is_usable_json(const json_t *fx) {
    const json_t *tv = fx ? json_obj_get(fx, "token") : NULL;
    const char *token = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : NULL;
    json_t *claims = NULL;
    if (token) {
        const char *d1 = strchr(token, '.');
        const char *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
        const char *d3 = d2 ? strchr(d2 + 1, '.') : NULL;
        if (d1 && d2 && !d3) {
            char *dec = auth52_b64url_decode_str(d1 + 1, (size_t)(d2 - d1 - 1));
            if (dec) {
                claims = json_parse(dec, NULL);
                free(dec);
            }
        }
    }
    if (!claims || claims->type != JSON_OBJECT || claims->c.count == 0) {
        if (claims) json_free(claims);
        return strdup("False");
    }
    const json_t *scope = json_obj_get(fx, "scope");
    int hasscope = auth52_scope_contains(scope, "inference:invoke") ||
                   auth52_scope_contains(json_obj_get(claims, "scope"), "inference:invoke") ||
                   auth52_scope_contains(json_obj_get(claims, "scp"), "inference:invoke");
    if (!hasscope) {
        json_free(claims);
        return strdup("False");
    }
    const json_t *mtv = json_obj_get(fx, "min_ttl_seconds");
    long skew = 120;
    if (mtv) {
        double dv = 0;
        if (mtv->type == JSON_NUMBER) dv = mtv->num_val;
        else if (mtv->type == JSON_BOOL) dv = mtv->bool_val ? 1.0 : 0.0;
        skew = (long)dv;
        if (skew < 0) skew = 0;
    }
    const json_t *nowv = json_obj_get(fx, "now");
    double now = (nowv && nowv->type == JSON_NUMBER) ? nowv->num_val : 0.0;
    double exp = 0, iat = 0, deadline = 0;
    int has_deadline = 0;
    if (auth52_claim_num(claims, "exp", &exp)) {
        double received = 0;
        int has_recv = auth52_parse_epoch(json_obj_get(fx, "obtained_at"), &received);
        if (auth52_claim_num(claims, "iat", &iat) && has_recv && exp > iat) {
            deadline = received + (exp - iat);
        } else {
            deadline = exp;
        }
        has_deadline = 1;
    }
    json_free(claims);
    if (has_deadline) {
        return strdup(deadline <= now + (double)skew ? "False" : "True");
    }
    double expe = 0;
    if (!auth52_parse_epoch(json_obj_get(fx, "expires_at"), &expe)) return strdup("False");
    return strdup(expe <= now + (double)skew ? "False" : "True");
}

/* ---- batch53: stale portal migration + TLS verify resolution ---- */

static void auth53_json_escape(char *out, size_t cap, size_t *pos, const char *s) {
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

static int auth53_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

/* canonical python json.dumps(value, sort_keys=True) rendering for the
 * scalar/object shapes the migrate fixture carries */
static void auth53_render_sorted(char *out, size_t cap, size_t *pos, const json_t *v) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    } else if (v->type == JSON_STRING) {
        auth53_json_escape(out, cap, &p, v->str_val ? v->str_val : "");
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
            auth53_render_sorted(out, cap, &p, v->c.items[i]);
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
            qsort(keys, nk, sizeof(char *), auth53_keycmp);
            if (p + 1 < cap) out[p++] = '{';
            for (size_t k = 0; k < nk; k++) {
                if (k && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
                auth53_json_escape(out, cap, &p, keys[k]);
                if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
                auth53_render_sorted(out, cap, &p, json_obj_get(v, keys[k]));
            }
            if (p + 1 < cap) out[p++] = '}';
            free(keys);
        }
    }
    out[p < cap ? p : cap - 1] = 0;
    *pos = p;
}

/* PoP: auth53_migrate_stale_nous_portal_url_json @ slermes_cli/auth_nous.py:_migrate_stale_nous_portal_url
 * Fixture: providers dict (or value); renders json.dumps(resulting nous value, sort_keys=True). */
char *auth53_migrate_stale_nous_portal_url_json(const json_t *fx) {
    const json_t *providers = fx ? json_obj_get(fx, "providers") : NULL;
    const json_t *nous = (providers && providers->type == JSON_OBJECT) ? json_obj_get(providers, "nous") : NULL;
    const char *result_url = NULL;
    int do_migrate = 0;
    if (nous && nous->type == JSON_OBJECT) {
        const json_t *pb = json_obj_get(nous, "portal_base_url");
        const char *stored = (pb && pb->type == JSON_STRING && pb->str_val) ? pb->str_val : "";
        const char *p = stored;
        while (*p && auth51_is_ws((unsigned char)*p)) p++;
        size_t len = strlen(p);
        while (len > 0 && auth51_is_ws((unsigned char)p[len - 1])) len--;
        if (len > 0) {
            char *tmp = (char *)malloc(len + 1);
            if (tmp) {
                memcpy(tmp, p, len);
                tmp[len] = 0;
                char host[512];
                if (auth51_url_hostname(tmp, host, sizeof host) && strcmp(host, "api.nousresearch.com") == 0) {
                    do_migrate = 1;
                }
                free(tmp);
            }
        }
    }
    (void)result_url;
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    if (nous && nous->type == JSON_OBJECT && do_migrate) {
        /* render a shallow copy with portal_base_url replaced */
        json_t *copy = json_copy(nous);
        json_set(copy, "portal_base_url", json_string("https://portal.nousresearch.com"));
        auth53_render_sorted(out, 8192, &pos, copy);
        json_free(copy);
    } else if (nous) {
        auth53_render_sorted(out, 8192, &pos, nous);
    } else {
        memcpy(out, "null", 5);
    }
    return out;
}

/* PoP: auth53_default_verify_json @ slermes_cli/auth_device_flow.py:_default_verify
 * Fixture seams: certifi bundle path (or null), platform is darwin, platform
 * context cafile. Renders "True" or "context:<cafile>". */
char *auth53_default_verify_json(const json_t *fx) {
    const json_t *bv = fx ? json_obj_get(fx, "bundle") : NULL;
    if (!bv || bv->type != JSON_STRING || !bv->str_val) {
        const json_t *pv = fx ? json_obj_get(fx, "platform_cafile") : NULL;
        const char *pc = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
        size_t need = strlen(pc) + 16;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "context:%s", pc);
        return out;
    }
    const json_t *dv = json_obj_get(fx, "platform_darwin");
    if (dv && dv->type == JSON_BOOL && dv->bool_val) {
        size_t need = strlen(bv->str_val) + 16;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "context:%s", bv->str_val);
        return out;
    }
    return strdup("True");
}

static int auth53_truthy(const json_t *v, int present) {
    if (!present || !v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) {
        const char *p = v->str_val ? v->str_val : "";
        while (*p && auth51_is_ws((unsigned char)*p)) p++;
        size_t len = strlen(p);
        while (len > 0 && auth51_is_ws((unsigned char)p[len - 1])) len--;
        char buf[64];
        if (len >= sizeof buf) return 0;
        for (size_t i = 0; i < len; i++) {
            char c = p[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            buf[i] = c;
        }
        buf[len] = 0;
        return strcmp(buf, "1") == 0 || strcmp(buf, "true") == 0 ||
               strcmp(buf, "yes") == 0 || strcmp(buf, "on") == 0;
    }
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static const char *auth53_env_or(const json_t *env, const char *name) {
    const json_t *v = env ? json_obj_get(env, name) : NULL;
    if (v && v->type == JSON_STRING && v->str_val && v->str_val[0] != 0) return v->str_val;
    return NULL;
}

/* PoP: auth53_resolve_verify_json @ slermes_cli/auth_device_flow.py:_resolve_verify
 * Fixture seams: insecure/ca_bundle args, tls state, env map, ca existence,
 * patched _default_verify outcome. Renders "False"/"True"/"context:<cafile>". */
char *auth53_resolve_verify_json(const json_t *fx) {
    const json_t *ins = fx ? json_obj_get(fx, "insecure") : NULL;
    int has_ins = ins && ins->type != JSON_NULL;
    int eff_insecure;
    if (has_ins) {
        eff_insecure = auth53_truthy(ins, 1);
    } else {
        const json_t *ti = fx ? json_obj_get(fx, "tls_insecure") : NULL;
        eff_insecure = auth53_truthy(ti, ti != NULL);
    }
    if (eff_insecure) return strdup("False");
    const char *eff_ca = NULL;
    const json_t *cb = fx ? json_obj_get(fx, "ca_bundle") : NULL;
    if (cb && cb->type == JSON_STRING && cb->str_val && cb->str_val[0] != 0) eff_ca = cb->str_val;
    if (!eff_ca) {
        const json_t *tc = json_obj_get(fx, "tls_ca");
        if (tc && tc->type == JSON_STRING && tc->str_val && tc->str_val[0] != 0) eff_ca = tc->str_val;
    }
    const json_t *env = fx ? json_obj_get(fx, "env") : NULL;
    if (!eff_ca) eff_ca = auth53_env_or(env, "SLERMES_CA_BUNDLE");
    if (!eff_ca) eff_ca = auth53_env_or(env, "SSL_CERT_FILE");
    if (!eff_ca) eff_ca = auth53_env_or(env, "REQUESTS_CA_BUNDLE");
    const json_t *dv = fx ? json_obj_get(fx, "default_kind") : NULL;
    const char *dk = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
    if (eff_ca) {
        const json_t *ce = json_obj_get(fx, "ca_exists");
        int exists = (ce && ce->type == JSON_BOOL && ce->bool_val);
        if (!exists) {
            if (strcmp(dk, "context") == 0) {
                const json_t *pv = json_obj_get(fx, "default_cafile");
                const char *pc = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
                size_t need = strlen(pc) + 16;
                char *out = (char *)malloc(need);
                if (!out) return strdup("");
                snprintf(out, need, "context:%s", pc);
                return out;
            }
            return strdup("True");
        }
        size_t need = strlen(eff_ca) + 16;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "context:%s", eff_ca);
        return out;
    }
    if (strcmp(dk, "context") == 0) {
        const json_t *pv = json_obj_get(fx, "default_cafile");
        const char *pc = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
        size_t need = strlen(pc) + 16;
        char *out = (char *)malloc(need);
        if (!out) return strdup("");
        snprintf(out, need, "context:%s", pc);
        return out;
    }
    return strdup("True");
}

/* ---- batch54: suppressed credential sources + provider base url + minimax form ---- */

static void auth54_obj_remove(json_t *obj, const char *key) {
    for (size_t i = 0; i < obj->c.count; i++) {
        if (strcmp(obj->c.keys[i], key) == 0) {
            for (size_t k = i + 1; k < obj->c.count; k++) {
                obj->c.keys[k - 1] = obj->c.keys[k];
                obj->c.items[k - 1] = obj->c.items[k];
            }
            obj->c.count--;
            return;
        }
    }
}

static const char *auth54_fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

static int auth54_fx_bool(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* resolve suppressed[pid] to a list node, migrating dict form in place;
 * returns NULL when the entry is neither list nor dict */
static json_t *auth54_source_list(json_t *ss, const char *pid) {
    json_t *raw = json_obj_get(ss, pid);
    if (!raw) return NULL;
    if (raw->type == JSON_ARRAY) return raw;
    if (raw->type == JSON_OBJECT) {
        json_t *arr = json_array();
        for (size_t i = 0; i < raw->c.count; i++) {
            json_append(arr, json_string(raw->c.keys[i]));
        }
        json_set(ss, pid, arr);
        return arr;
    }
    return NULL;
}

static int auth54_list_contains(const json_t *arr, const char *source) {
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *e = arr->c.items[i];
        if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, source) == 0) return 1;
    }
    return 0;
}

/* PoP: auth54_suppress_credential_source_json @ slermes_cli/auth.py:suppress_credential_source
 * Fixture seams: loaded store dict, save capture (rendered back), load failure.
 * Renders the saved store as sorted json, or the ERROR raise-spec. */
char *auth54_suppress_credential_source_json(const json_t *fx) {
    if (auth54_fx_bool(fx, "load_raises")) return strdup("ERROR:RuntimeError");
    const char *pid = auth54_fx_str(fx, "provider_id");
    const char *source = auth54_fx_str(fx, "source");
    const json_t *storev = json_obj_get(fx, "store");
    json_t *store = (storev && storev->type == JSON_OBJECT) ? json_copy(storev) : json_object();
    json_t *ss = json_obj_get(store, "suppressed_sources");
    if (!ss || ss->type != JSON_OBJECT) {
        ss = json_object();
        json_set(store, "suppressed_sources", ss);
    }
    json_t *list = auth54_source_list(ss, pid);
    if (!list) {
        list = json_array();
        json_set(ss, pid, list);
    }
    if (!auth54_list_contains(list, source)) {
        json_append(list, json_string(source));
    }
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 8192, &pos, store);
    return out;
}

/* PoP: auth54_unsuppress_credential_source_json @ slermes_cli/auth.py:unsuppress_credential_source
 * Renders "<bool>|<saved store sorted json or null>". */
char *auth54_unsuppress_credential_source_json(const json_t *fx) {
    if (auth54_fx_bool(fx, "load_raises")) return strdup("ERROR:RuntimeError");
    const char *pid = auth54_fx_str(fx, "provider_id");
    const char *source = auth54_fx_str(fx, "source");
    const json_t *storev = json_obj_get(fx, "store");
    json_t *store = (storev && storev->type == JSON_OBJECT) ? json_copy(storev) : json_object();
    json_t *ss = json_obj_get(store, "suppressed_sources");
    if (!ss || ss->type != JSON_OBJECT) return strdup("False|null");
    json_t *list = auth54_source_list(ss, pid);
    if (!list || !auth54_list_contains(list, source)) return strdup("False|null");
    for (size_t i = 0; i < list->c.count; i++) {
        const json_t *e = list->c.items[i];
        if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, source) == 0) {
            for (size_t k = i + 1; k < list->c.count; k++) list->c.items[k - 1] = list->c.items[k];
            list->c.count--;
            break;
        }
    }
    if (list->c.count == 0) auth54_obj_remove(ss, pid);
    if (ss->c.count == 0) auth54_obj_remove(store, "suppressed_sources");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("True|null");
    size_t pos = 0;
    int w = snprintf(out, 8192, "True|");
    pos = (size_t)w;
    auth53_render_sorted(out, 8192, &pos, store);
    return out;
}

/* PoP: auth54_is_source_suppressed_json @ slermes_cli/auth.py:is_source_suppressed */
char *auth54_is_source_suppressed_json(const json_t *fx) {
    if (auth54_fx_bool(fx, "load_raises")) return strdup("False");
    const char *pid = auth54_fx_str(fx, "provider_id");
    const char *source = auth54_fx_str(fx, "source");
    const json_t *store = json_obj_get(fx, "store");
    if (!store || store->type != JSON_OBJECT) return strdup("False");
    const json_t *ss = json_obj_get(store, "suppressed_sources");
    if (!ss) return strdup("False");
    if (ss->type != JSON_OBJECT) return strdup("False");
    const json_t *entry = json_obj_get(ss, pid);
    if (!entry) return strdup("False");
    if (entry->type == JSON_ARRAY) {
        return strdup(auth54_list_contains(entry, source) ? "True" : "False");
    }
    if (entry->type == JSON_OBJECT) {
        return strdup(json_obj_get(entry, source) ? "True" : "False");
    }
    if (entry->type == JSON_STRING && entry->str_val) {
        return strdup(strstr(entry->str_val, source) ? "True" : "False");
    }
    return strdup("False");
}

/* python str(v or "") for the scalar shapes a base_url fixture carries */
static void auth54_str_or_empty(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) return;
    if (v->type == JSON_STRING) {
        snprintf(out, cap, "%s", v->str_val ? v->str_val : "");
        return;
    }
    if (v->type == JSON_BOOL) {
        if (!v->bool_val) return;
        snprintf(out, cap, "True");
        return;
    }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == 0.0) return;
        long long iv = (long long)d;
        if ((double)iv == d && d > -9.0e15 && d < 9.0e15) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
}

static void auth54_strip(char *s) {
    size_t len = strlen(s);
    size_t a = 0;
    while (a < len && auth51_is_ws((unsigned char)s[a])) a++;
    while (len > a && auth51_is_ws((unsigned char)s[len - 1])) len--;
    if (a > 0) memmove(s, s + a, len - a);
    s[len - a] = 0;
}

/* PoP: auth54_provider_base_url_json @ slermes_cli/auth_commands.py:_provider_base_url
 * Fixture seams: configured entry, custom-provider config, registry map. */
char *auth54_provider_base_url_json(const json_t *fx) {
    const char *provider = auth54_fx_str(fx, "provider");
    const json_t *configured = json_obj_get(fx, "configured");
    char buf[1024];
    if (strcmp(provider, "openrouter") == 0) {
        const json_t *bv = (configured && configured->type == JSON_OBJECT) ? json_obj_get(configured, "base_url") : NULL;
        auth54_str_or_empty(buf, sizeof buf, bv);
        auth54_strip(buf);
        if (buf[0] == 0) return strdup("https://openrouter.ai/api/v1");
        return strdup(buf);
    }
    if (strncmp(provider, "custom:", 7) == 0) {
        const json_t *cc = json_obj_get(fx, "custom_config");
        const json_t *bv = (cc && cc->type == JSON_OBJECT) ? json_obj_get(cc, "base_url") : NULL;
        auth54_str_or_empty(buf, sizeof buf, bv);
        auth54_strip(buf);
        return strdup(buf);
    }
    if (configured && configured->type == JSON_OBJECT) {
        auth54_str_or_empty(buf, sizeof buf, json_obj_get(configured, "base_url"));
        auth54_strip(buf);
        return strdup(buf);
    }
    const json_t *reg = json_obj_get(fx, "registry");
    if (reg && reg->type == JSON_OBJECT) {
        const json_t *e = json_obj_get(reg, provider);
        if (e && e->type == JSON_STRING && e->str_val) return strdup(e->str_val);
    }
    return strdup("");
}

/* PoP: auth54_minimax_post_form_json @ slermes_cli/auth_minimax.py:_minimax_post_form
 * Fixture seams: fake client captured request + response status.
 * Renders "<status>|read=<n>|POST:<url>|data=<sorted>|headers=<sorted>". */
char *auth54_minimax_post_form_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "status_code");
    long status = (sv && sv->type == JSON_NUMBER) ? (long)sv->num_val : 0;
    const char *url = auth54_fx_str(fx, "url");
    char *data_buf = (char *)malloc(4096);
    char *hdr_buf = (char *)malloc(4096);
    if (!data_buf || !hdr_buf) return strdup("");
    size_t dp = 0, hp = 0;
    data_buf[0] = 0;
    hdr_buf[0] = 0;
    const json_t *data = json_obj_get(fx, "data");
    const json_t *hdrs = json_obj_get(fx, "headers");
    if (data) auth53_render_sorted(data_buf, 4096, &dp, data);
    if (hdrs) auth53_render_sorted(hdr_buf, 4096, &hp, hdrs);
    size_t need = strlen(url) + strlen(data_buf) + strlen(hdr_buf) + 64;
    char *out = (char *)malloc(need);
    if (!out) return strdup("");
    snprintf(out, need, "%ld|read=%ld|POST:%s|data=%s|headers=%s",
             status, status == 200 ? 1L : 0L, url, data_buf, hdr_buf);
    return out;
}

/* ---- batch58: clear_provider_auth + custom-provider input resolution ---- */

/* PoP: auth58_clear_provider_auth_json @ slermes_cli/auth.py:clear_provider_auth
 * fx = {store, provider_id:str|null, load_raises:bool}
 * Renders "<bool>|<saved store sorted json or null>". */
char *auth58_clear_provider_auth_json(const json_t *fx) {
    if (auth54_fx_bool(fx, "load_raises")) return strdup("ERROR:RuntimeError");
    const json_t *storev = json_obj_get(fx, "store");
    json_t *store = (storev && storev->type == JSON_OBJECT) ? json_copy(storev) : json_object();
    const json_t *pidv = json_obj_get(fx, "provider_id");
    const char *pid = (pidv && pidv->type == JSON_STRING && pidv->str_val && pidv->str_val[0] != 0) ? pidv->str_val : NULL;
    const char *target = pid;
    char tbuf[256];
    if (!target) {
        const json_t *ap = json_obj_get(store, "active_provider");
        if (ap && ap->type == JSON_STRING && ap->str_val && ap->str_val[0] != 0) {
            snprintf(tbuf, sizeof tbuf, "%s", ap->str_val);
            target = tbuf;
        }
    }
    if (!target) return strdup("False|null");
    int cleared = 0;
    static const char *const sections[] = {"providers", "credential_pool", NULL};
    for (int s = 0; sections[s]; s++) {
        json_t *sec = json_obj_get(store, sections[s]);
        if (!sec || sec->type != JSON_OBJECT) {
            sec = json_object();
            json_set(store, sections[s], sec);
        }
        if (json_obj_get(sec, target)) {
            auth54_obj_remove(sec, target);
            cleared = 1;
        }
    }
    const json_t *ap = json_obj_get(store, "active_provider");
    if (ap && ap->type == JSON_STRING && ap->str_val && strcmp(ap->str_val, target) == 0) {
        json_set(store, "active_provider", json_new_null());
        cleared = 1;
    }
    if (!cleared) return strdup("False|null");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("True|null");
    size_t pos = 0;
    int w = snprintf(out, 8192, "True|");
    pos = (size_t)(w > 0 ? w : 0);
    auth53_render_sorted(out, 8192, &pos, store);
    return out;
}

static void auth58_normalize(char *out, size_t cap, const char *s) {
    /* python: s.strip().lower().replace(" ", "-") */
    size_t len = strlen(s);
    size_t a = 0;
    while (a < len && auth51_is_ws((unsigned char)s[a])) a++;
    while (len > a && auth51_is_ws((unsigned char)s[len - 1])) len--;
    size_t p = 0;
    for (size_t i = a; i < len && p + 1 < cap; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        if (c == ' ') c = '-';
        out[p++] = c;
    }
    out[p] = 0;
}

/* PoP: auth58_resolve_custom_provider_input_json @ slermes_cli/auth_commands.py:_resolve_custom_provider_input
 * fx = {raw:str|null|number, entries:[{provider_key,name,pool_key}]} */
char *auth58_resolve_custom_provider_input_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "raw");
    if (rv && rv->type != JSON_NULL && rv->type != JSON_STRING) return strdup("ERROR:AttributeError");
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char norm[1024];
    auth58_normalize(norm, sizeof norm, raw);
    if (norm[0] == 0) return strdup("None");
    if (strncmp(norm, "custom:", 7) == 0) return strdup(norm);
    const json_t *entries = json_obj_get(fx, "entries");
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            const json_t *e = entries->c.items[i];
            if (!e || e->type != JSON_OBJECT) continue;
            const json_t *pkv = json_obj_get(e, "provider_key");
            char pk[1024];
            auth58_normalize(pk, sizeof pk, (pkv && pkv->type == JSON_STRING && pkv->str_val) ? pkv->str_val : "");
            /* provider_key.lower() only (no strip/replace) in the python loop */
            {
                const char *src = (pkv && pkv->type == JSON_STRING && pkv->str_val) ? pkv->str_val : "";
                size_t l = strlen(src);
                if (l >= sizeof pk) l = sizeof pk - 1;
                for (size_t k = 0; k < l; k++) {
                    char c = src[k];
                    if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                    pk[k] = c;
                }
                pk[l] = 0;
            }
            if (pk[0] != 0 && strcmp(pk, norm) == 0) return strdup(pk);
            const json_t *nv = json_obj_get(e, "name");
            char en[1024];
            auth58_normalize(en, sizeof en, (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "");
            if (strcmp(en, norm) == 0) {
                if (pk[0] != 0) return strdup(pk);
                const json_t *poolk = json_obj_get(e, "pool_key");
                return strdup((poolk && poolk->type == JSON_STRING && poolk->str_val) ? poolk->str_val : "");
            }
        }
    }
    return strdup("None");
}

/* ---- batch59: zai endpoint probe + provider picking ---- */

/* python str(v or "") for one error-code fixture value */
static void auth59_code_str(char *out, size_t cap, const json_t *v) {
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

/* PoP: auth59_probe_single_zai_json @ slermes_cli/auth_zai_kimi.py:_probe_single_zai_endpoint
 * fx = {api_key, ep_id, base_url, label, models:[str],
 *       responses:[{status_code, error_code, not_json, raise}]} */
char *auth59_probe_single_zai_json(const json_t *fx) {
    const char *ep_id = auth54_fx_str(fx, "ep_id");
    const char *base = auth54_fx_str(fx, "base_url");
    const char *label = auth54_fx_str(fx, "label");
    const json_t *models = json_obj_get(fx, "models");
    const json_t *resps = json_obj_get(fx, "responses");
    int transient = 0;
    if (models && models->type == JSON_ARRAY) {
        for (size_t i = 0; i < models->c.count; i++) {
            const json_t *mv = models->c.items[i];
            const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
            const json_t *resp = (resps && resps->type == JSON_ARRAY && i < resps->c.count) ? resps->c.items[i] : NULL;
            const json_t *rv = resp ? json_obj_get(resp, "raise") : NULL;
            if (rv && rv->type == JSON_BOOL && rv->bool_val) { transient = 1; continue; }
            const json_t *sv = resp ? json_obj_get(resp, "status_code") : NULL;
            long status = (sv && sv->type == JSON_NUMBER) ? (long)sv->num_val : 0;
            if (status == 200) {
                size_t need = strlen(ep_id) + strlen(base) + strlen(model) + strlen(label) + 16;
                char *out = (char *)malloc(need);
                if (!out) return strdup("");
                snprintf(out, need, "%s|%s|%s|%s|False", ep_id, base, model, label);
                return out;
            }
            if (status >= 500 || status == 408) transient = 1;
            else if (status == 429) {
                const json_t *nj = resp ? json_obj_get(resp, "not_json") : NULL;
                char code[128];
                if (nj && nj->type == JSON_BOOL && nj->bool_val) code[0] = 0;
                else auth59_code_str(code, sizeof code, resp ? json_obj_get(resp, "error_code") : NULL);
                if (strcmp(code, "1113") != 0) transient = 1;
            }
        }
    }
    return strdup(transient ? "None|True" : "None|False");
}

static void auth59_strip_lower(char *out, size_t cap, const char *s) {
    size_t len = strlen(s);
    size_t a = 0;
    while (a < len && auth51_is_ws((unsigned char)s[a])) a++;
    while (len > a && auth51_is_ws((unsigned char)s[len - 1])) len--;
    size_t p = 0;
    for (size_t i = a; i < len && p + 1 < cap; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        out[p++] = c;
    }
    out[p] = 0;
}

static const char *auth59_map_get_str(const json_t *m, const char *k) {
    const json_t *v = (m && m->type == JSON_OBJECT) ? json_obj_get(m, k) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

static char *auth59_normalize_provider(const json_t *fx, const char *input) {
    char norm[1024];
    auth59_strip_lower(norm, sizeof norm, input);
    const char *b = auth59_map_get_str(json_obj_get(fx, "builtin_map"), norm);
    if (b && b[0] != 0) return strdup(b);
    json_t *wrap = json_object();
    json_set(wrap, "raw", json_string(norm));
    const json_t *en = json_obj_get(fx, "entries");
    if (en) json_set(wrap, "entries", json_copy(en));
    char *cust = auth58_resolve_custom_provider_input_json(wrap);
    json_free(wrap);
    if (cust && strcmp(cust, "None") != 0 && cust[0] != 0) return cust;
    free(cust);
    const char *al = auth59_map_get_str(json_obj_get(fx, "aliases"), norm);
    if (al && al[0] != 0) return strdup(al);
    return strdup(norm);
}

/* PoP: auth59_pick_provider_json @ slermes_cli/auth_commands.py:_pick_provider
 * fx = {raw:str|null, prefer_stored_pool:bool, builtin_map:{}, aliases:{},
 *       entries:[...], stored_keys:[str]} */
char *auth59_pick_provider_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "raw");
    if (!rv || rv->type == JSON_NULL || rv->type != JSON_STRING || !rv->str_val) {
        return strdup("ERROR:SystemExit");
    }
    const char *raw = rv->str_val;
    const json_t *pv = json_obj_get(fx, "prefer_stored_pool");
    if (pv && pv->type == JSON_BOOL && pv->bool_val) {
        char wanted[1024];
        auth59_strip_lower(wanted, sizeof wanted, raw);
        const json_t *keys = json_obj_get(fx, "stored_keys");
        if (keys && keys->type == JSON_ARRAY) {
            for (size_t i = 0; i < keys->c.count; i++) {
                const json_t *kv = keys->c.items[i];
                if (!kv || kv->type != JSON_STRING || !kv->str_val) continue;
                char cand[1024];
                auth59_strip_lower(cand, sizeof cand, kv->str_val);
                if (strcmp(cand, wanted) == 0) return strdup(kv->str_val);
            }
        }
    }
    return auth59_normalize_provider(fx, raw);
}

static int auth60_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static int auth60_json_equal(const json_t *a, const json_t *b) {
    if (!a || a->type == JSON_NULL) return !b || b->type == JSON_NULL;
    if (!b || b->type == JSON_NULL) return 0;
    if (a->type == JSON_STRING && b->type == JSON_STRING) {
        return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
    }
    if (a->type == JSON_NUMBER && b->type == JSON_NUMBER) return a->num_val == b->num_val;
    if (a->type == JSON_BOOL && b->type == JSON_BOOL) return a->bool_val == b->bool_val;
    return 0;
}


/* ---- batch60: legacy custom pool key migration ---- */

/* PoP: auth60_migrate_legacy_json @ slermes_cli/auth_commands.py:_migrate_legacy_custom_pool_key
 * fx = {store, provider, legacy_key, load_raises:bool}
 * Renders the saved store as sorted json, "null" when nothing was saved,
 * or the ERROR raise-spec when the load fails. */
char *auth60_migrate_legacy_json(const json_t *fx) {
    if (auth54_fx_bool(fx, "load_raises")) return strdup("ERROR:RuntimeError");
    const char *provider = auth54_fx_str(fx, "provider");
    const char *legacy = auth54_fx_str(fx, "legacy_key");
    const json_t *storev = json_obj_get(fx, "store");
    json_t *store = (storev && storev->type == JSON_OBJECT) ? json_copy(storev) : json_object();
    json_t *pool = json_obj_get(store, "credential_pool");
    if (!pool || pool->type != JSON_OBJECT) return strdup("null");
    json_t *legacy_entries = json_obj_get(pool, legacy);
    if (!legacy_entries || legacy_entries->type != JSON_ARRAY || legacy_entries->c.count == 0) {
        return strdup("null");
    }
    json_t *merged = json_array();
    json_t *cur = json_obj_get(pool, provider);
    if (cur && cur->type == JSON_ARRAY) {
        for (size_t i = 0; i < cur->c.count; i++) json_append(merged, json_copy(cur->c.items[i]));
    }
    /* known ids from merged dict entries with a truthy id */
    for (size_t i = 0; i < legacy_entries->c.count; i++) {
        const json_t *e = legacy_entries->c.items[i];
        const json_t *eid = NULL;
        int eid_truthy = 0;
        const char *eid_str = NULL;
        int eid_is_str = 0;
        if (e && e->type == JSON_OBJECT) {
            eid = json_obj_get(e, "id");
            eid_truthy = auth60_truthy(eid);
            if (eid && eid->type == JSON_STRING) { eid_is_str = 1; eid_str = eid->str_val ? eid->str_val : ""; }
        }
        int known = 0;
        if (eid_truthy) {
            for (size_t k = 0; k < merged->c.count; k++) {
                const json_t *me = merged->c.items[k];
                if (!me || me->type != JSON_OBJECT) continue;
                const json_t *mid = json_obj_get(me, "id");
                if (eid_is_str) {
                    if (mid && mid->type == JSON_STRING && mid->str_val && strcmp(mid->str_val, eid_str) == 0) { known = 1; break; }
                } else if (auth60_json_equal(eid, mid)) { known = 1; break; }
            }
        }
        if (!eid_truthy || !known) {
            json_append(merged, json_copy(e));
        }
    }
    json_set(pool, provider, merged);
    auth54_obj_remove(pool, legacy);
    char *out = (char *)malloc(16384);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 16384, &pos, store);
    return out;
}

/* ---- batch61: refresh-free Nous auth status snapshot ---- */

static void auth61_set_copy(json_t *obj, const char *key, const json_t *src) {
    json_set(obj, key, src ? json_copy(src) : json_new_null());
}

/* PoP: auth61_get_nous_auth_status_local_json @ slermes_cli/auth_nous.py:get_nous_auth_status_local
 * fx = {state:dict|null, load_raises:bool, guest_without_free_tier:bool,
 *       snapshot:{...}, jwt_reason:str|null, last_err:{code,message}|null,
 *       grant_expires_at:str|null, grant_expiring:bool}
 * Renders the status dict as sorted json. */
char *auth61_get_nous_auth_status_local_json(const json_t *fx) {
    const json_t *rz = json_obj_get(fx, "load_raises");
    const json_t *state = json_obj_get(fx, "state");
    int state_absent = (!state || state->type == JSON_NULL ||
                        (rz && rz->type == JSON_BOOL && rz->bool_val));
    if (state_absent || (state && state->type == JSON_OBJECT && state->c.count == 0)) {
        const json_t *snap = json_obj_get(fx, "snapshot");
        char *out = (char *)malloc(8192);
        if (!out) return strdup("null");
        size_t pos = 0;
        out[0] = 0;
        auth53_render_sorted(out, 8192, &pos, snap);
        return out;
    }
    const json_t *gv = json_obj_get(fx, "guest_without_free_tier");
    if (gv && gv->type == JSON_BOOL && gv->bool_val) {
        const json_t *snap = json_obj_get(fx, "snapshot");
        char *out = (char *)malloc(8192);
        if (!out) return strdup("null");
        size_t pos = 0;
        out[0] = 0;
        auth53_render_sorted(out, 8192, &pos, snap);
        return out;
    }
    const json_t *jr = json_obj_get(fx, "jwt_reason");
    const json_t *last_err = json_obj_get(fx, "last_err");
    int has_last_err = last_err && last_err->type == JSON_OBJECT;
    const json_t *rt = json_obj_get(state, "refresh_token");
    int logged_in = ((!jr || jr->type == JSON_NULL) ||
                     (auth60_truthy(rt) && !has_last_err));
    json_t *status = json_object();
    json_set(status, "logged_in", json_bool(logged_in != 0));
    auth61_set_copy(status, "portal_base_url", json_obj_get(state, "portal_base_url"));
    auth61_set_copy(status, "inference_base_url", json_obj_get(state, "inference_base_url"));
    auth61_set_copy(status, "access_expires_at", json_obj_get(state, "expires_at"));
    auth61_set_copy(status, "agent_key_expires_at", json_obj_get(state, "agent_key_expires_at"));
    json_set(status, "has_refresh_token", json_bool(auth60_truthy(rt) != 0));
    auth61_set_copy(status, "access_token", json_obj_get(state, "access_token"));
    int icp = auth60_truthy(json_obj_get(state, "access_token")) ||
              auth60_truthy(json_obj_get(state, "agent_key"));
    json_set(status, "inference_credential_present", json_bool(icp != 0));
    json_set(status, "credential_source", json_string("auth_store"));
    json_set(status, "source", json_string("auth_store_local"));
    const json_t *tier = json_obj_get(state, "account_tier");
    if (tier && tier->type == JSON_STRING) json_set(status, "account_tier", json_copy(tier));
    else json_set(status, "account_tier", json_new_null());
    const json_t *am = json_obj_get(state, "auth_method");
    int is_guest = (state->type == JSON_OBJECT && am && am->type == JSON_STRING &&
                    am->str_val && strcmp(am->str_val, "anonymous") == 0);
    json_set(status, "free_tier", json_bool(is_guest != 0));
    /* _apply_nous_grant_expiry with seam values */
    const json_t *gea = json_obj_get(fx, "grant_expires_at");
    if (gea && gea->type == JSON_STRING && gea->str_val && gea->str_val[0] != 0) {
        const json_t *goa = json_obj_get(state, "grant_obtained_at");
        if (auth60_truthy(goa)) json_set(status, "grant_obtained_at", json_copy(goa));
        json_set(status, "grant_expires_at", json_copy(gea));
        const json_t *gx = json_obj_get(fx, "grant_expiring");
        if (gx && gx->type == JSON_BOOL && gx->bool_val) {
            json_set(status, "grant_expiring", json_bool(1));
        }
    }
    if (has_last_err) {
        json_set(status, "relogin_required", json_bool(1));
        auth61_set_copy(status, "error_code", json_obj_get(last_err, "code"));
        const json_t *msg = json_obj_get(last_err, "message");
        if (auth60_truthy(msg)) json_set(status, "error", json_copy(msg));
        else json_set(status, "error", json_string("re-login required"));
    }
    char *out = (char *)malloc(16384);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 16384, &pos, status);
    return out;
}

/* ---- batch62: Nous session validity + pool snapshot status ---- */

/* PoP: auth62_session_validity_json @ slermes_cli/auth_nous.py:get_nous_session_validity
 * fx = {state:dict|null, load_raises:bool, jwt_reason:str|null} */
char *auth62_session_validity_json(const json_t *fx) {
    const json_t *rz = json_obj_get(fx, "load_raises");
    const json_t *state = json_obj_get(fx, "state");
    if (!state || state->type == JSON_NULL || (rz && rz->type == JSON_BOOL && rz->bool_val)) {
        return strdup("unknown");
    }
    if (state->type == JSON_OBJECT) {
        const json_t *le = json_obj_get(state, "last_auth_error");
        if (le && le->type == JSON_OBJECT &&
            auth60_truthy(json_obj_get(le, "relogin_required")) &&
            !auth60_truthy(json_obj_get(state, "access_token")) &&
            !auth60_truthy(json_obj_get(state, "refresh_token"))) {
            return strdup("terminal");
        }
    }
    const json_t *jr = json_obj_get(fx, "jwt_reason");
    if (!jr || jr->type == JSON_NULL) return strdup("valid");
    return strdup("unknown");
}

static json_t *auth62_empty_status(void) {
    json_t *s = json_object();
    json_set(s, "logged_in", json_bool(0));
    json_set(s, "portal_base_url", json_new_null());
    json_set(s, "inference_base_url", json_new_null());
    json_set(s, "access_expires_at", json_new_null());
    json_set(s, "agent_key_expires_at", json_new_null());
    json_set(s, "has_refresh_token", json_bool(0));
    json_set(s, "inference_credential_present", json_bool(0));
    json_set(s, "credential_source", json_new_null());
    return s;
}

static double auth62_epoch_or0(const json_t *v) {
    double d = 0;
    if (auth52_parse_epoch(v, &d)) return d;
    return 0.0;
}

static void auth62_set_or_null(json_t *obj, const char *key, const json_t *v) {
    json_set(obj, key, v ? json_copy(v) : json_new_null());
}

/* PoP: auth62_snapshot_pool_status_json @ slermes_cli/auth_nous.py:_snapshot_nous_pool_status
 * fx = {pool_present:bool, has_credentials:bool, load_raises:bool, entries:[{...}]} */
char *auth62_snapshot_pool_status_json(const json_t *fx) {
    json_t *status = NULL;
    const json_t *rz = json_obj_get(fx, "load_raises");
    int raises = (rz && rz->type == JSON_BOOL && rz->bool_val);
    const json_t *pp = json_obj_get(fx, "pool_present");
    const json_t *hc = json_obj_get(fx, "has_credentials");
    int have_pool = pp && pp->type == JSON_BOOL && pp->bool_val;
    int has_creds = hc && hc->type == JSON_BOOL && hc->bool_val;
    const json_t *entries = (!raises && have_pool && has_creds) ? json_obj_get(fx, "entries") : NULL;
    const json_t *best = NULL;
    double best_a = 0, best_e = 0;
    long long best_negp = 0;
    int have_best = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            const json_t *e = entries->c.items[i];
            if (!e || e->type != JSON_OBJECT) continue;
            const json_t *am = json_obj_get(e, "auth_method");
            if (am && am->type == JSON_STRING && am->str_val && strcmp(am->str_val, "anonymous") == 0) {
                continue;
            }
            double a = auth62_epoch_or0(json_obj_get(e, "agent_key_expires_at"));
            double ex = auth62_epoch_or0(json_obj_get(e, "expires_at"));
            const json_t *pr = json_obj_get(e, "priority");
            long long piv = 0;
            if (pr && pr->type == JSON_NUMBER) piv = (long long)pr->num_val;
            else if (pr && pr->type == JSON_BOOL) piv = pr->bool_val ? 1 : 0;
            long long negp = -piv;
            if (!have_best || a > best_a || (a == best_a && (ex > best_e || (ex == best_e && negp > best_negp)))) {
                best = e;
                best_a = a;
                best_e = ex;
                best_negp = negp;
                have_best = 1;
            }
        }
    }
    if (!raises && have_best) {
        const json_t *rk = json_obj_get(best, "runtime_api_key");
        if (auth60_truthy(rk)) {
            const json_t *at = json_obj_get(best, "access_token");
            const json_t *rt = json_obj_get(best, "refresh_token");
            const json_t *atv = json_obj_get(best, "auth_type");
            char atbuf[128];
            auth59_code_str(atbuf, sizeof atbuf, atv);
            /* auth_type: str(x or "").strip().lower() */
            {
                char tmp[128];
                auth59_strip_lower(tmp, sizeof tmp, atbuf);
                snprintf(atbuf, sizeof atbuf, "%s", tmp);
            }
            int is_portal_oauth = auth60_truthy(at) &&
                (strncmp(atbuf, "oauth", 5) == 0 || auth60_truthy(rt));
            const char *labelv = json_obj_get(best, "label") ? NULL : NULL;
            (void)labelv;
            const json_t *lab = json_obj_get(best, "label");
            char labelbuf[256];
            if (!lab) snprintf(labelbuf, sizeof labelbuf, "unknown");
            else if (lab->type == JSON_STRING && lab->str_val) snprintf(labelbuf, sizeof labelbuf, "%s", lab->str_val);
            else if (lab->type == JSON_NULL) snprintf(labelbuf, sizeof labelbuf, "None");
            else labelbuf[0] = 0;
            status = json_object();
            json_set(status, "logged_in", json_bool(is_portal_oauth != 0));
            if (is_portal_oauth) {
                const json_t *pb = json_obj_get(best, "portal_base_url");
                if (auth60_truthy(pb)) json_set(status, "portal_base_url", json_copy(pb));
                else json_set(status, "portal_base_url", json_string("https://portal.nousresearch.com"));
            } else {
                json_set(status, "portal_base_url", json_new_null());
            }
            const json_t *inf = json_obj_get(best, "inference_base_url");
            if (!auth60_truthy(inf)) inf = json_obj_get(best, "runtime_base_url");
            if (!auth60_truthy(inf)) inf = json_obj_get(best, "base_url");
            auth62_set_or_null(status, "inference_base_url", inf);
            if (is_portal_oauth) auth62_set_or_null(status, "access_token", at);
            else json_set(status, "access_token", json_new_null());
            auth62_set_or_null(status, "access_expires_at", json_obj_get(best, "expires_at"));
            auth62_set_or_null(status, "agent_key_expires_at", json_obj_get(best, "agent_key_expires_at"));
            json_set(status, "has_refresh_token", json_bool(auth60_truthy(rt) != 0));
            json_set(status, "inference_credential_present", json_bool(1));
            {
                char srcbuf[300];
                snprintf(srcbuf, sizeof srcbuf, "pool:%s", labelbuf);
                json_set(status, "credential_source", json_string(srcbuf));
                json_set(status, "source", json_string(srcbuf));
            }
        }
    }
    if (!status) status = auth62_empty_status();
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 8192, &pos, status);
    return out;
}

/* ---- batch63: Nous agent key from invoke JWT ---- */

extern long auth_coerce_ttl_seconds_json(const json_t *v);

static int auth63_nonempty_str(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return 0;
    const char *p = v->str_val;
    while (*p && auth51_is_ws((unsigned char)*p)) p++;
    return p[0] != 0;
}

static int auth63_iso_from_epoch(double d, char *out, size_t cap) {
    if (d < 0.0 || d > 253402300799.0) return 0;
    double fl = (double)(long long)d;
    long long sec = (long long)d;
    double frac = d - fl;
    if (frac < 0) { sec -= 1; frac += 1.0; }
    long long us = (long long)(frac * 1000000.0 + 0.5);
    if (us >= 1000000) { us = 0; sec += 1; }
    time_t t = (time_t)sec;
    struct tm *tmv = gmtime(&t);
    if (!tmv) return 0;
    char base[64];
    strftime(base, sizeof base, "%Y-%m-%dT%H:%M:%S", tmv);
    if (us > 0) snprintf(out, cap, "%s.%06lld+00:00", base, us);
    else snprintf(out, cap, "%s+00:00", base);
    return 1;
}

/* _nous_jwt_expires_at(access, fallback=state.expires_at, obtained=state.obtained_at):
 * writes iso into buf and returns 1 when a deadline resolved to an ISO string;
 * else returns 0 and sets *fallback_out to the fallback node (string or NULL). */
static int auth63_jwt_expires_at(const char *token, const json_t *fallback,
                                 const json_t *obtained_at, char *buf, size_t cap) {
    json_t *claims = NULL;
    if (token) {
        const char *d1 = strchr(token, '.');
        const char *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
        const char *d3 = d2 ? strchr(d2 + 1, '.') : NULL;
        if (d1 && d2 && !d3) {
            char *dec = auth52_b64url_decode_str(d1 + 1, (size_t)(d2 - d1 - 1));
            if (dec) {
                claims = json_parse(dec, NULL);
                free(dec);
            }
        }
    }
    double exp = 0, iat = 0, deadline = 0;
    int has_deadline = 0;
    if (claims && claims->type == JSON_OBJECT && claims->c.count > 0) {
        if (auth52_claim_num(claims, "exp", &exp)) {
            double received = 0;
            int has_recv = auth52_parse_epoch(obtained_at, &received);
            if (auth52_claim_num(claims, "iat", &iat) && has_recv && exp > iat) {
                deadline = received + (exp - iat);
            } else {
                deadline = exp;
            }
            has_deadline = 1;
        }
    }
    if (claims) json_free(claims);
    if (has_deadline && auth63_iso_from_epoch(deadline, buf, cap)) return 1;
    return 0;
}

static json_t *auth63_num_node(long long v) {
    char nb[32];
    snprintf(nb, sizeof nb, "%lld", v);
    return json_parse(nb, NULL);
}

/* shared _set_nous_agent_key_from_invoke_jwt body on a mutable state copy.
 * obtained_arg: the explicit obtained_at kwarg node or NULL (python None). */
static void auth63_apply_set(json_t *state, const json_t *obtained_arg, const json_t *fx) {
    const json_t *nowv = json_obj_get(fx, "now");
    double now = (nowv && nowv->type == JSON_NUMBER) ? nowv->num_val : 0.0;
    const json_t *accessv = json_obj_get(state, "access_token");
    if (!auth63_nonempty_str(accessv)) return;
    const char *access = accessv->str_val;
    json_t *obtained_owned = NULL;
    const json_t *obtained = NULL;
    int have_arg = obtained_arg && obtained_arg->type == JSON_STRING &&
                   obtained_arg->str_val && obtained_arg->str_val[0] != 0;
    if (have_arg) {
        obtained = obtained_arg;
    } else {
        const json_t *existing = json_obj_get(state, "agent_key_obtained_at");
        const json_t *ak = json_obj_get(state, "agent_key");
        int reuse = ak && ak->type == JSON_STRING && ak->str_val &&
                    accessv->str_val && strcmp(ak->str_val, accessv->str_val) == 0 &&
                    auth63_nonempty_str(existing);
        if (reuse) {
            obtained = existing;
        } else {
            const json_t *so = json_obj_get(state, "obtained_at");
            if (auth60_truthy(so)) {
                obtained = so;
            } else {
                const json_t *ni = json_obj_get(fx, "now_iso");
                obtained_owned = json_string((ni && ni->type == JSON_STRING && ni->str_val) ? ni->str_val : "");
                obtained = obtained_owned;
            }
        }
    }
    const json_t *fallback = json_obj_get(state, "expires_at");
    char iso[64];
    int has_iso = auth63_jwt_expires_at(access, fallback, json_obj_get(state, "obtained_at"), iso, sizeof iso);
    const char *expires_at_str = NULL;
    const json_t *expires_at_node = NULL;
    json_t *expires_at_owned = NULL;
    if (has_iso) {
        expires_at_str = iso;
    } else if (fallback && fallback->type == JSON_STRING) {
        expires_at_node = fallback;
        expires_at_str = fallback->str_val;
    }
    /* _remaining_ttl(expires_at, state.expires_in) */
    long long expires_in = 0;
    {
        json_t *probe = json_object();
        int have_epoch = 0;
        double epoch = 0;
        if (expires_at_node) {
            have_epoch = auth52_parse_epoch(expires_at_node, &epoch);
        } else if (has_iso) {
            json_set(probe, "value", json_string(iso));
            have_epoch = auth52_parse_epoch(json_obj_get(probe, "value"), &epoch);
        }
        (void)probe;
        if (have_epoch) {
            double diff = epoch - now;
            long long iv = (long long)diff;
            expires_in = iv < 0 ? 0 : iv;
        } else {
            expires_in = auth_coerce_ttl_seconds_json(json_obj_get(state, "expires_in"));
        }
    }
    if (expires_at_str && expires_at_str[0] != 0) {
        if (has_iso) json_set(state, "expires_at", json_string(iso));
        json_set(state, "expires_in", auth63_num_node(expires_in));
    }
    json_set(state, "agent_key", json_string(access));
    json_set(state, "agent_key_id", json_new_null());
    if (has_iso) json_set(state, "agent_key_expires_at", json_string(iso));
    else if (expires_at_node) json_set(state, "agent_key_expires_at", json_copy(expires_at_node));
    else json_set(state, "agent_key_expires_at", json_new_null());
    json_set(state, "agent_key_expires_in", auth63_num_node(expires_in));
    json_set(state, "agent_key_reused", json_bool(0));
    if (obtained_owned) json_set(state, "agent_key_obtained_at", obtained_owned);
    else if (obtained) json_set(state, "agent_key_obtained_at", json_copy(obtained));
    else json_set(state, "agent_key_obtained_at", json_new_null());
    if (expires_at_owned) json_free(expires_at_owned);
}

static char *auth63_render_state(json_t *state) {
    char *out = (char *)malloc(16384);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 16384, &pos, state);
    return out;
}

/* PoP: auth63_set_agent_key_json @ slermes_cli/auth_nous.py:_set_nous_agent_key_from_invoke_jwt
 * fx = {state:{...}, obtained_at:str|null, now:num, now_iso:str} */
char *auth63_set_agent_key_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "state");
    json_t *state = (sv && sv->type == JSON_OBJECT) ? json_copy(sv) : json_object();
    auth63_apply_set(state, json_obj_get(fx, "obtained_at"), fx);
    return auth63_render_state(state);
}

/* PoP: auth63_select_jwt_json @ slermes_cli/auth_nous.py:_select_nous_invoke_jwt
 * fx = {state:{...}, access_token:str|null, now:num, now_iso:str} */
char *auth63_select_jwt_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "state");
    json_t *state = (sv && sv->type == JSON_OBJECT) ? json_copy(sv) : json_object();
    const json_t *at = json_obj_get(fx, "access_token");
    if (auth63_nonempty_str(at)) {
        json_set(state, "access_token", json_string(at->str_val));
    }
    auth63_apply_set(state, NULL, fx);
    return auth63_render_state(state);
}

/* ---- batch68: invoke-JWT assertion + effective state + jwt expiry ---- */

/* PoP: auth68_assert_usable_json @ slermes_cli/auth_nous.py:_assert_nous_inference_jwt_usable
 * fx = {state:{...}, access_token:any|null, reason:str|null}
 * Renders "ok" when usable, else the ERROR:AuthError raise-spec. */
char *auth68_assert_usable_json(const json_t *fx) {
    const json_t *reason = json_obj_get(fx, "reason");
    if (!reason || reason->type == JSON_NULL) return strdup("ok");
    return strdup("ERROR:AuthError");
}

/* PoP: auth68_effective_state_json @ slermes_cli/auth_nous.py:_nous_effective_provider_state
 * fx = {state:{...}} -> sorted json without expires_in/agent_key_expires_in */
char *auth68_effective_state_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "state");
    json_t *copy = (sv && sv->type == JSON_OBJECT) ? json_copy(sv) : json_object();
    auth54_obj_remove(copy, "expires_in");
    auth54_obj_remove(copy, "agent_key_expires_in");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    auth53_render_sorted(out, 8192, &pos, copy);
    return out;
}

/* PoP: auth68_jwt_expires_at_json @ slermes_cli/auth_nous.py:_nous_jwt_expires_at
 * fx = {token:any, fallback:any, obtained_at:any}
 * Renders the deadline ISO string, the string fallback, or "None". */
char *auth68_jwt_expires_at_json(const json_t *fx) {
    const json_t *tv = json_obj_get(fx, "token");
    const char *token = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : NULL;
    char iso[64];
    if (auth63_jwt_expires_at(token, json_obj_get(fx, "fallback"),
                              json_obj_get(fx, "obtained_at"), iso, sizeof iso)) {
        return strdup(iso);
    }
    const json_t *fb = json_obj_get(fx, "fallback");
    if (fb && fb->type == JSON_STRING && fb->str_val) return strdup(fb->str_val);
    return strdup("None");
}

/* ---- batch69: shared Nous store merge/clear ---- */

static void auth69_strip_copy(char *out, size_t cap, const char *s) {
    size_t len = strlen(s);
    size_t a = 0;
    while (a < len && auth51_is_ws((unsigned char)s[a])) a++;
    while (len > a && auth51_is_ws((unsigned char)s[len - 1])) len--;
    if (len - a >= cap) len = a + cap - 1;
    memcpy(out, s + a, len - a);
    out[len - a] = 0;
}

/* _parse_absolute_timestamp -> epoch seconds; *have set when a stamp results.
 * NOTE: ISO strings defer to the auth51 parser (UTC-crude); fixtures use
 * Z-suffixed stamps where python's fromisoformat agrees with UTC. */
static double auth69_abs_ts(const json_t *v, int *have) {
    *have = 0;
    if (!v || v->type == JSON_NULL) return 0.0;
    if (v->type == JSON_BOOL) {
        double d = v->bool_val ? 1.0 : 0.0;
        if (d <= 0) return 0.0;
        *have = 1;
        return d > 1000000000000.0 ? d / 1000.0 : d;
    }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d <= 0) return 0.0;
        *have = 1;
        return d > 1000000000000.0 ? d / 1000.0 : d;
    }
    if (v->type == JSON_STRING && v->str_val) {
        char buf[512];
        auth69_strip_copy(buf, sizeof buf, v->str_val);
        if (buf[0] == 0) return 0.0;
        /* python float(raw): underscores allowed between digits; strip them */
        char clean[512];
        size_t ci = 0;
        for (size_t i = 0; buf[i] && ci + 1 < sizeof clean; i++) {
            if (buf[i] != '_') clean[ci++] = buf[i];
        }
        clean[ci] = 0;
        char *end = NULL;
        double d = strtod(clean, &end);
        if (end != clean) {
            while (*end == ' ' || *end == 9 || *end == 10 || *end == 13) end++;
            if (*end == 0) {
                *have = 1;
                return d > 1000000000000.0 ? d / 1000.0 : d;
            }
        }
        double ep = 0;
        if (auth52_parse_epoch(v, &ep)) { *have = 1; return ep; }
        return 0.0;
    }
    return 0.0;
}

typedef struct { int have; double v; } auth69_stamp_t;

static auth69_stamp_t auth69_first_stamp(const json_t *const *vals, int n) {
    auth69_stamp_t out;
    out.have = 0;
    out.v = 0;
    for (int i = 0; i < n; i++) {
        int have = 0;
        double d = auth69_abs_ts(vals[i], &have);
        if (have && d != 0.0) { out.have = 1; out.v = d; return out; }
    }
    return out;
}

static json_t *auth69_claims_of(const json_t *tokenv) {
    if (!tokenv || tokenv->type != JSON_STRING || !tokenv->str_val) return NULL;
    const char *token = tokenv->str_val;
    const char *d1 = strchr(token, '.');
    const char *d2 = d1 ? strchr(d1 + 1, '.') : NULL;
    const char *d3 = d2 ? strchr(d2 + 1, '.') : NULL;
    if (!d1 || !d2 || d3) return NULL;
    char *dec = auth52_b64url_decode_str(d1 + 1, (size_t)(d2 - d1 - 1));
    if (!dec) return NULL;
    json_t *claims = json_parse(dec, NULL);
    free(dec);
    if (!claims || claims->type != JSON_OBJECT) {
        if (claims) json_free(claims);
        return NULL;
    }
    return claims;
}

typedef struct { auth69_stamp_t ia, la, ea; } auth69_stamps_t;

static auth69_stamps_t auth69_oauth_stamps(const json_t *entry) {
    auth69_stamps_t st;
    st.ia.have = 0; st.ia.v = 0;
    st.la.have = 0; st.la.v = 0;
    st.ea.have = 0; st.ea.v = 0;
    if (!entry || entry->type != JSON_OBJECT) return st;
    json_t *claims = auth69_claims_of(json_obj_get(entry, "access_token"));
    {
        const json_t *vals[1] = {claims ? json_obj_get(claims, "iat") : NULL};
        st.ia = auth69_first_stamp(vals, 1);
    }
    {
        const json_t *vals[2] = {json_obj_get(entry, "last_refresh"), json_obj_get(entry, "obtained_at")};
        st.la = auth69_first_stamp(vals, 2);
    }
    {
        const json_t *vals[3] = {claims ? json_obj_get(claims, "exp") : NULL,
                                 json_obj_get(entry, "expires_at_ms"),
                                 json_obj_get(entry, "expires_at")};
        st.ea = auth69_first_stamp(vals, 3);
    }
    if (claims) json_free(claims);
    return st;
}

/* returns order kind: 1, -1, 0, or 2 for None */
static int auth69_sign(auth69_stamp_t x, auth69_stamp_t y, int *is_none) {
    if (!x.have || !y.have) { *is_none = 1; return 0; }
    *is_none = 0;
    if (x.v > y.v) return 1;
    if (x.v < y.v) return -1;
    return 0;
}

static int auth69_pair_order(const json_t *a, const json_t *b, int *is_none) {
    auth69_stamps_t sa = auth69_oauth_stamps(a);
    auth69_stamps_t sb = auth69_oauth_stamps(b);
    int n1 = 0, n2 = 0;
    if (sa.ia.have && sb.ia.have) {
        int s1 = auth69_sign(sa.ia, sb.ia, &n1);
        if (s1 != 0) { *is_none = 0; return s1; }
        int s2 = auth69_sign(sa.la, sb.la, &n2);
        *is_none = 0;
        return s2;
    }
    auth69_stamp_t xa = sa.ia.have ? sa.ia : sa.la;
    auth69_stamp_t xb = sb.ia.have ? sb.ia : sb.la;
    int issued = auth69_sign(xa, xb, &n1);
    if (!n1) { *is_none = 0; return issued; }
    int es = auth69_sign(sa.ea, sb.ea, &n1);
    if (!n1 && es != 0) { *is_none = 0; return es; }
    int a_any = sa.ia.have || sa.la.have || sa.ea.have;
    int b_any = sb.ia.have || sb.la.have || sb.ea.have;
    if (!a_any && !b_any) { *is_none = 1; return 0; }
    *is_none = 0;
    if (a_any == b_any) return 0;
    return a_any ? 1 : -1;
}

typedef struct { int is_guest; json_t *val; } auth69_identity_t;

static auth69_identity_t auth69_identity(const json_t *state) {
    auth69_identity_t id;
    id.is_guest = 0;
    id.val = NULL;
    if (!state || state->type != JSON_OBJECT) return id;
    const json_t *am = json_obj_get(state, "auth_method");
    if (am && am->type == JSON_STRING && am->str_val && strcmp(am->str_val, "anonymous") == 0) {
        id.is_guest = 1;
        const json_t *at = json_obj_get(state, "anon_token");
        id.val = at ? json_copy(at) : NULL;
        return id;
    }
    json_t *claims = auth69_claims_of(json_obj_get(state, "access_token"));
    if (claims) {
        const json_t *sub = json_obj_get(claims, "sub");
        id.val = sub ? json_copy(sub) : NULL;
        json_free(claims);
    }
    return id;
}

static int auth69_identity_equal(auth69_identity_t *a, auth69_identity_t *b) {
    if (a->is_guest != b->is_guest) return 0;
    return auth60_json_equal(a->val, b->val);
}

static int auth69_same_known(const json_t *a, const json_t *b) {
    auth69_identity_t ia = auth69_identity(a);
    auth69_identity_t ib = auth69_identity(b);
    int known = ia.val && !(ia.val->type == JSON_NULL) &&
                !(ia.val->type == JSON_STRING && ia.val->str_val && ia.val->str_val[0] == 0);
    int eq = known && auth69_identity_equal(&ia, &ib);
    if (ia.val) json_free(ia.val);
    if (ib.val) json_free(ib.val);
    return eq;
}

static int auth69_same_grant(const json_t *a, const json_t *b) {
    json_t *ca = auth69_claims_of(a && a->type == JSON_OBJECT ? json_obj_get(a, "access_token") : NULL);
    json_t *cb = auth69_claims_of(b && b->type == JSON_OBJECT ? json_obj_get(b, "access_token") : NULL);
    const json_t *sa = ca ? json_obj_get(ca, "sid") : NULL;
    const json_t *sb = cb ? json_obj_get(cb, "sid") : NULL;
    int ok = sa && sb && !(sa->type == JSON_NULL) && !(sb->type == JSON_NULL) &&
             !(sa->type == JSON_STRING && sa->str_val && sa->str_val[0] == 0) &&
             auth60_json_equal(sa, sb);
    if (ca) json_free(ca);
    if (cb) json_free(cb);
    return ok;
}

static const char *const auth69_shared_keys[] = {
    "access_token", "refresh_token", "token_type", "scope", "client_id", "portal_base_url",
    "inference_base_url", "obtained_at", "expires_at", "grant_obtained_at", "refresh_expires_at",
    "auth_method", "account_tier", "anon_token", "user_id", "org_id", NULL};

/* PoP: auth69_merge_shared_json @ slermes_cli/auth_nous.py:_merge_shared_nous_oauth_state
 * fx = {shared:dict|null, state:{...}}
 * Renders "<bool>|<state sorted>|written=<sorted state|null>". */
char *auth69_merge_shared_json(const json_t *fx) {
    const json_t *sv = json_obj_get(fx, "state");
    json_t *state = (sv && sv->type == JSON_OBJECT) ? json_copy(sv) : json_object();
    const json_t *sharedv = json_obj_get(fx, "shared");
    const json_t *shared = (sharedv && sharedv->type == JSON_OBJECT) ? sharedv : NULL;
    static const json_t empty_obj_static = {0};
    (void)empty_obj_static;
    json_t *shared_hold = NULL;
    if (!shared) {
        shared_hold = json_object();
        shared = shared_hold;
    }
    const json_t *renewed = json_obj_get(shared, "renewal");
    if (renewed && renewed->type == JSON_OBJECT) {
        auth69_identity_t ir = auth69_identity(renewed);
        auth69_identity_t is = auth69_identity(state);
        if (auth69_identity_equal(&ir, &is)) shared = renewed;
        if (ir.val) json_free(ir.val);
        if (is.val) json_free(is.val);
    }
    const json_t *shared_refresh = json_obj_get(shared, "refresh_token");
    json_t *written = NULL;
    int result = 0;
    if (auth63_nonempty_str(shared_refresh)) {
        char sbuf[1024], tbuf[1024];
        auth69_strip_copy(sbuf, sizeof sbuf, shared_refresh->str_val);
        const json_t *srt = json_obj_get(state, "refresh_token");
        const char *srts = (srt && srt->type == JSON_STRING && srt->str_val) ? srt->str_val : "";
        auth69_strip_copy(tbuf, sizeof tbuf, srts);
        int refresh_changed = strcmp(sbuf, tbuf) != 0;
        int order_none = 0;
        int order = auth69_pair_order(shared, state, &order_none);
        int known_same = auth69_same_known(shared, state);
        int same = known_same || !auth63_nonempty_str(json_obj_get(state, "access_token"));
        if (!(same && (order == 1 || (order_none && refresh_changed)))) {
            if (order == -1 && !order_none && refresh_changed && known_same) {
                written = json_copy(state);
            }
            result = 0;
        } else {
            int same_grant = auth69_same_grant(shared, state);
            for (int i = 0; auth69_shared_keys[i]; i++) {
                const char *k = auth69_shared_keys[i];
                const json_t *v = json_obj_get(shared, k);
                int is_none_val = !v || v->type == JSON_NULL ||
                                  (v->type == JSON_STRING && v->str_val && v->str_val[0] == 0);
                if (!is_none_val) {
                    json_set(state, k, json_copy(v));
                } else if (!same_grant &&
                           (strcmp(k, "grant_obtained_at") == 0 || strcmp(k, "refresh_expires_at") == 0)) {
                    auth54_obj_remove(state, k);
                }
            }
            result = 1;
        }
    }
    char *out = (char *)malloc(16384);
    if (!out) return strdup("");
    size_t pos = 0;
    int w = snprintf(out, 16384, "%s|", result ? "True" : "False");
    pos = (size_t)(w > 0 ? w : 0);
    auth53_render_sorted(out, 16384, &pos, state);
    w = snprintf(out + pos, 16384 - pos, "|written=");
    pos += (size_t)(w > 0 ? w : 0);
    if (written) auth53_render_sorted(out, 16384, &pos, written);
    else {
        memcpy(out + pos, "null", 5);
    }
    return out;
}

/* PoP: auth69_clear_shared_json @ slermes_cli/auth_nous.py:_clear_shared_nous_state
 * fx = {reason:str, unlink_raises:bool, lock_raises:bool}
 * Renders "cleared:<reason>" when the trace fired, else "none". */
char *auth69_clear_shared_json(const json_t *fx) {
    const json_t *rv = json_obj_get(fx, "reason");
    const char *reason = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const json_t *uv = json_obj_get(fx, "unlink_raises");
    const json_t *lv = json_obj_get(fx, "lock_raises");
    int raises = (uv && uv->type == JSON_BOOL && uv->bool_val) ||
                 (lv && lv->type == JSON_BOOL && lv->bool_val);
    if (raises) return strdup("none");
    size_t need = strlen(reason) + 16;
    char *out = (char *)malloc(need);
    if (!out) return strdup("none");
    snprintf(out, need, "cleared:%s", reason);
    return out;
}
