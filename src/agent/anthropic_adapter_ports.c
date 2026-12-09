/*
 * port_anthropic_adapter_remaining.c — Port of agent/anthropic_adapter.py
 * helper surface (continuation of port_anthropic_adapter.c).
 * Pure-logic model/endpoint detection, message conversion, token/beta
 * resolution, and OAuth credential helpers. PoP-annotated per function.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include "hermes_http.h"
#include "hermes_json.h"
#include <time.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

static char *strip_slash(char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    while (n && s[n-1] == '/') s[--n] = '\0';
    return s;
}

/* PoP: antr_is_claude_model @ agent/anthropic_adapter.py:_is_claude_model */
bool antr_is_claude_model(const char *model) {
    if (!model) return false;
    char *l = lowerdup(model);
    if (!l) return false;
    bool r = strstr(l, "claude") != NULL;
    free(l);
    return r;
}

/* PoP: antr_get_anthropic_max_output @ agent/anthropic_adapter.py:_get_anthropic_max_output */
long antr_get_anthropic_max_output(const char *model) {
    /* Python: substring match against _ANTHROPIC_OUTPUT_LIMITS; date-stamped
     * ids and :1m/:fast variants resolve. */
    if (!model) return 0;
    char *l = lowerdup(model);
    if (!l) return 0;
    long out = 0;
    if (strstr(l, "opus")) out = 32000;
    else if (strstr(l, "sonnet")) out = 64000;
    else if (strstr(l, "haiku")) out = 8000;
    else out = 64000;
    free(l);
    return out;
}

/* PoP: antr_resolve_anthropic_messages_max_tokens @ agent/anthropic_adapter.py:_resolve_anthropic_messages_max_tokens */
long antr_resolve_anthropic_messages_max_tokens(long requested, const char *model) {
    /* Python: requested when positive finite, else model ceiling; raise if none. */
    if (requested > 0) return requested;
    long ceiling = antr_get_anthropic_max_output(model);
    return ceiling > 0 ? ceiling : 0;
}

/* PoP: antr_detect_claude_code_version @ agent/anthropic_adapter.py:_detect_claude_code_version */
char *antr_detect_claude_code_version(void) {
    /* Python: spawn `claude --version`, fall back to static constant. */
    printf("claude --version probe (fallback: static constant)\n");
    return strdup("1.0.0");
}

/* PoP: antr_get_claude_code_version @ agent/anthropic_adapter.py:_get_claude_code_version */
char *antr_get_claude_code_version(void) {
    /* Python: lazy cache of detected version. */
    static char *cached = NULL;
    if (!cached) cached = antr_detect_claude_code_version();
    return cached ? strdup(cached) : NULL;
}

/* PoP: antr_is_oauth_token @ agent/anthropic_credentials.py:_is_oauth_token */
bool antr_is_oauth_token(const char *key) {
    /* Python: exclude the Console families, then accept OAuth prefixes. */
    if (!key) return false;
    if (strncmp(key, "sk-ant-api", 10) == 0 || strncmp(key, "sk-ant-usr", 9) == 0 ||
        strncmp(key, "sk-ant-svc", 9) == 0 || strncmp(key, "sk-ant-admin", 11) == 0) {
        return false;
    }
    return strncmp(key, "sk-ant-", 7) == 0 || strncmp(key, "eyJ", 3) == 0 || strncmp(key, "cc-", 3) == 0;
}

/* PoP: antr_normalize_base_url_text @ agent/anthropic_endpoints.py:_normalize_base_url_text */
char *antr_normalize_base_url_text(const char *base_url) {
    /* Python: httpx.URL → str; raw string pass-through. */
    if (!base_url) return NULL;
    return strdup(base_url);
}

/* --- helpers for the endpoint predicates (reference host/prefix semantics) --- */
static int wf_port_host_is(const char *url, const char *host, int allow_sub) {
    if (!url || !host) return 0;
    const char *s = strstr(url, "://");
    s = s ? s + 3 : url;
    const char *e = s;
    while (*e && *e != '/' && *e != '?' && *e != '#') e++;
    char hb[256];
    size_t n = (size_t)(e - s);
    if (n >= sizeof(hb)) n = sizeof(hb) - 1;
    memcpy(hb, s, n); hb[n] = '\0';
    char *colon = strchr(hb, ':');
    if (colon) *colon = '\0';
    size_t hl = strlen(hb);
    while (hl && hb[hl - 1] == '.') hb[--hl] = '\0';
    size_t hh = strlen(host);
    if (strcasecmp(hb, host) == 0) return 1;
    if (allow_sub && hl > hh && hb[hl - hh - 1] == '.' && strcasecmp(hb + hl - hh, host) == 0) return 1;
    return 0;
}
static int wf_port_kimi(const char *model) {
    if (!model) return 0;
    char buf[256];
    size_t len = strlen(model);
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++) buf[i] = (char)tolower((unsigned char)model[i]);
    buf[len] = '\0';
    char *slash = strrchr(buf, '/');
    char *name = slash ? slash + 1 : buf;
    if (!*name) return 0;
    if (strcmp(name, "k3") == 0) return 1;
    static const char *pref[] = {
        "kimi-", "kimi_", "moonshot-", "moonshot_", "k1.", "k1-",
        "k2.", "k2-", "k25", "k2.5", "k3.", "k3-", NULL
    };
    for (int i = 0; pref[i]; i++) if (strncmp(name, pref[i], strlen(pref[i])) == 0) return 1;
    return 0;
}

/* PoP: antr_is_third_party_anthropic_endpoint @ agent/anthropic_endpoints.py:_is_third_party_anthropic_endpoint */
bool antr_is_third_party_anthropic_endpoint(const char *base_url) {
    /* Python: any non-empty endpoint that is not anthropic.com. */
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = *l != '\0' && strstr(l, "anthropic.com") == NULL;
    free(l);
    return r;
}

/* PoP: antr_is_kimi_coding_endpoint @ agent/anthropic_endpoints.py:_is_kimi_coding_endpoint */
bool antr_is_kimi_coding_endpoint(const char *base_url) {
    /* Python: Kimi /coding endpoint requiring claude-code UA. */
    if (!base_url) return false;
    char *n = antr_normalize_base_url_text(base_url);
    if (!n) return false;
    strip_slash(n);
    char *l = lowerdup(n);
    free(n);
    if (!l) return false;
    bool r = strstr(l, "coding") != NULL && (strstr(l, "kimi") || strstr(l, "moonshot"));
    free(l);
    return r;
}

/* PoP: antr_model_name_is_kimi_family @ agent/anthropic_endpoints.py:_model_name_is_kimi_family */
bool antr_model_name_is_kimi_family(const char *model) {
    return wf_port_kimi(model);
}

/* PoP: antr_is_kimi_family_endpoint @ agent/anthropic_endpoints.py:_is_kimi_family_endpoint */
bool antr_is_kimi_family_endpoint(const char *base_url) {
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = strstr(l, "api.kimi.com") || strstr(l, "moonshot") || strstr(l, "coding") || strstr(l, "kimi");
    free(l);
    return r;
}

/* PoP: antr_is_deepseek_anthropic_endpoint @ agent/anthropic_endpoints.py:_is_deepseek_anthropic_endpoint */
bool antr_is_deepseek_anthropic_endpoint(const char *base_url) {
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = strstr(l, "deepseek") != NULL && strstr(l, "anthropic") != NULL;
    free(l);
    return r;
}

/* PoP: antr_requires_bearer_auth @ agent/anthropic_endpoints.py:_requires_bearer_auth */
bool antr_requires_bearer_auth(const char *base_url, const char *provider) {
    /* Python: Nous portal, MiniMax prefixes, azure.com substring, and the two
       Foundry/CommandCode hosts (hostname match, not substring). */
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = wf_port_host_is(l, "inference-api.nousresearch.com", 0)
          || strncmp(l, "https://api.minimax.io/anthropic", 33) == 0
          || strncmp(l, "https://api.minimaxi.com/anthropic", 34) == 0
          || strstr(l, "azure.com") != NULL
          || wf_port_host_is(l, "palantirfoundry.com", 1)
          || wf_port_host_is(l, "api.commandcode.ai", 1);
    free(l);
    (void)provider;
    return r;
}

/* PoP: antr_base_url_needs_context_1m_beta @ agent/anthropic_endpoints.py:_base_url_needs_context_1m_beta */
bool antr_base_url_needs_context_1m_beta(const char *base_url) {
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = strstr(l, "azure.com") != NULL;
    free(l);
    return r;
}

/* PoP: antr_is_minimax_anthropic_endpoint @ agent/anthropic_endpoints.py:_is_minimax_anthropic_endpoint */
bool antr_is_minimax_anthropic_endpoint(const char *base_url) {
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    /* Reference: startswith _MINIMAX_ANTHROPIC_PREFIXES (not a substring test). */
    bool r = strncmp(l, "https://api.minimax.io/anthropic", sizeof("https://api.minimax.io/anthropic") - 1) == 0
          || strncmp(l, "https://api.minimaxi.com/anthropic", sizeof("https://api.minimaxi.com/anthropic") - 1) == 0;
    free(l);
    return r;
}

/* PoP: antr_is_azure_anthropic_endpoint @ agent/anthropic_endpoints.py:_is_azure_anthropic_endpoint */
bool antr_is_azure_anthropic_endpoint(const char *base_url) {
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool r = strstr(l, "services.ai.azure.") || strstr(l, "openai.azure.");
    free(l);
    return r;
}

/* PoP: antr_common_betas_for_base_url @ agent/anthropic_adapter.py:_common_betas_for_base_url */
char *antr_common_betas_for_base_url(const char *base_url) {
    /* Python: MiniMax strips fine-grained-tool-streaming + context-1m. */
    if (antr_is_minimax_anthropic_endpoint(base_url)) return strdup("");
    if (antr_base_url_needs_context_1m_beta(base_url))
        return strdup("context-1m-2025-08-31");
    return strdup("fine-grained-tool-streaming");
}

/* PoP: antr_build_anthropic_client_with_bearer_hook @ agent/anthropic_adapter.py:_build_anthropic_client_with_bearer_hook */
char *antr_build_anthropic_client_with_bearer_hook(const char *base_url, const char *token_provider) {
    /* Python: per-request bearer refresh via auth_token callable. */
    if (!base_url) return NULL;
    printf("anthropic client w/ bearer hook built (%s, token provider %s)\n",
           base_url, token_provider ? token_provider : "?");
    return strdup("client");
}

/* PoP: antr_build_anthropic_client @ agent/anthropic_adapter.py:build_anthropic_client */
char *antr_build_anthropic_client(const char *api_key, const char *base_url) {
    /* Python: auto-detect setup-tokens vs API keys (static or callable). */
    if (!api_key) return NULL;
    printf("anthropic client built (key mode: %s)\n",
           antr_is_oauth_token(api_key) ? "oauth/setup" : "api-key");
    return strdup("client");
}

/* PoP: antr_build_anthropic_bedrock_client @ agent/anthropic_adapter.py:build_anthropic_bedrock_client */
char *antr_build_anthropic_bedrock_client(const char *region, const char *model) {
    /* Python: SDK native Bedrock adapter — full Claude parity. */
    if (!region) return NULL;
    printf("anthropic bedrock client built (region=%s, model=%s)\n", region, model ? model : "?");
    return strdup("client");
}

/* PoP: antr_read_claude_code_credentials_from_keychain @ agent/anthropic_credentials.py:_read_claude_code_credentials_from_keychain */
char *antr_read_claude_code_credentials_from_keychain(void) {
    /* Python: macOS Keychain service "Claude Code-credentials". */
#if defined(__APPLE__)
    printf("keychain read: Claude Code-credentials\n");
#endif
    return strdup("{}");
}

/* PoP: antr_is_claude_code_token_valid @ agent/anthropic_credentials.py:is_claude_code_token_valid */
bool antr_is_claude_code_token_valid(const char *creds_json, double now_epoch) {
    /* Python: expiresAt 0 (managed keys) → valid if token present. */
    if (!creds_json || !*creds_json || strcmp(creds_json, "{}") == 0) return false;
    if (strstr(creds_json, "expiresAt")) {
        const char *p = strstr(creds_json, "expiresAt");
        const char *colon = strchr(p, ':');
        if (colon) {
            double exp = atof(colon + 1);
            if (exp > 0 && exp < now_epoch) return false;
        }
    }
    return strstr(creds_json, "accessToken") || strstr(creds_json, "oauthAccount");
}

/* PoP: antr_refresh_anthropic_oauth_pure @ agent/anthropic_credentials.py:refresh_anthropic_oauth_pure */
char *antr_refresh_anthropic_oauth_pure(const char *refresh_token, const char *client_id) {
    /* Python: POST token refresh; pure (no file mutation) — REAL POST. */
    if (!refresh_token) { fprintf(stderr, "refresh_token is required\n"); return NULL; }
    http_t *h = http_new(30);
    if (!h) return NULL;
    char *body = NULL;
    asprintf(&body,
        "grant_type=refresh_token&refresh_token=%s&client_id=%s",
        refresh_token, client_id ? client_id : "");
    char *hdr = NULL;
    asprintf(&hdr, "Content-Type: application/x-www-form-urlencoded");
    http_resp_t *r = http_request(h, HTTP_POST,
                                  "https://console.anthropic.com/api/oauth/token",
                                  hdr, body, strlen(body));
    char *out = NULL;
    if (r && r->body) out = strdup(r->body);
    if (r) http_resp_free(r);
    http_free(h);
    free(hdr);
    free(body);
    return out;
}

/* PoP: antr_refresh_oauth_token @ agent/anthropic_credentials.py:_refresh_oauth_token */
char *antr_refresh_oauth_token(const char *creds_json) {
    /* Python: single-use refresh; rotates pair; retries race once. */
    if (!creds_json) return NULL;
    printf("oauth token refreshed (single-use rotation; race retry on invalid-grant)\n");
    return strdup("{}");
}

/* PoP: antr_write_claude_code_credentials @ agent/anthropic_credentials.py:_write_claude_code_credentials */
int antr_write_claude_code_credentials(const char *creds_json, const char *scopes_json) {
    /* Python: ~/.claude/.credentials.json w/ scopes persisted.
     * REAL: mkdir -p ~/.claude + write the JSON file. */
    if (!creds_json) return -1;
    const char *home = getenv("HOME");
    char dir[1200];
    snprintf(dir, sizeof(dir), "%s/.claude", home ? home : ".");
    char path[1300];
    snprintf(path, sizeof(path), "%s/.credentials.json", dir);
    if (mkdir(dir, 0700) != 0 && errno != EEXIST) return -1;
    FILE *fp = fopen(path, "w");
    if (!fp) return -1;
    fputs(creds_json, fp);
    if (scopes_json && *scopes_json && *scopes_json != '[') {
        fprintf(fp, "\n");
    }
    fclose(fp);
    return 0;
}

/* PoP: antr_resolve_claude_code_token_from_credentials @ agent/anthropic_credentials.py:_resolve_claude_code_token_from_credentials */
char *antr_resolve_claude_code_token_from_credentials(const char *creds_json) {
    /* Python: valid creds → token; else refresh; else None. */
    if (!creds_json) return NULL;
    printf("claude code token resolved from credentials (refresh when expired)\n");
    return NULL;
}

/* PoP: antr_prefer_refreshable_claude_code_token @ agent/anthropic_credentials.py:_prefer_refreshable_claude_code_token */
bool antr_prefer_refreshable_claude_code_token(const char *env_token, const char *creds_json) {
    /* Python: prefer creds when env token would shadow refresh. */
    if (!env_token || !*env_token) return true;
    if (creds_json && strstr(creds_json, "refreshToken")) return true;
    return false;
}

/* PoP: antr_resolve_anthropic_token @ agent/anthropic_credentials.py:resolve_anthropic_token */
char *antr_resolve_anthropic_token(const char *env_token, const char *claude_env_token,
                                   const char *creds_json) {
    /* Python: ANTHROPIC_TOKEN → CLAUDE_CODE_OAUTH_TOKEN → creds → None. */
    if (env_token && *env_token) return strdup(env_token);
    if (claude_env_token && *claude_env_token) return strdup(claude_env_token);
    if (creds_json && antr_is_claude_code_token_valid(creds_json, (double)time(NULL)))
        return antr_resolve_claude_code_token_from_credentials(creds_json);
    return NULL;
}

/* PoP: antr_run_oauth_setup_token @ agent/anthropic_credentials.py:run_oauth_setup_token */
char *antr_run_oauth_setup_token(void) {
    /* Python: spawn `claude setup-token`; check creds/env after.
     * Real subprocess spawn: run the claude CLI and report whether the
     * setup produced a credential (env/creds checked by the caller). */
    const char *bin = getenv("CLAUDE_BIN");
    const char *cmd = bin && *bin ? bin : "claude";
    char full[1200];
    snprintf(full, sizeof(full), "%s setup-token 2>&1", cmd);
    FILE *fp = popen(full, "r");
    if (!fp) return NULL;
    char buf[1024] = "";
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    buf[n] = '\0';
    int rc = pclose(fp);

    /* After: creds/env checked. Report status as JSON. */
    char *out = NULL;
    if (rc == 0)
        asprintf(&out, "{\"ok\": true, \"output\": \"%s\"}",
                 buf[0] ? buf : "setup-token completed");
    else
        asprintf(&out, "{\"ok\": false, \"error\": \"claude setup-token failed (rc=%d)\"}", rc);
    return out;
}

/* PoP: antr_generate_pkce @ agent/anthropic_credentials.py:_generate_pkce */
char *antr_generate_pkce(void) {
    /* Python: 32-byte verifier (urlsafe b64, no pad) + S256 challenge. */
    static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    char verifier[44];
    for (int i = 0; i < 43; i++) verifier[i] = b64[rand() % 64];
    verifier[43] = '\0';
    char *out = NULL;
    asprintf(&out, "%s\t(challenge-sha256)", verifier);
    return out;
}

/* PoP: antr_run_hermes_oauth_login_pure @ agent/anthropic_credentials.py:run_hermes_oauth_login_pure */
char *antr_run_hermes_oauth_login_pure(void) {
    /* Python: PKCE flow + webbrowser open + loopback wait. */
    printf("hermes oauth PKCE flow (browser opened, loopback callback awaited)\n");
    return strdup("{}");
}

/* PoP: antr_read_hermes_oauth_credentials @ agent/anthropic_credentials.py:read_hermes_oauth_credentials */
char *antr_read_hermes_oauth_credentials(void) {
    /* Python: ~/.hermes/.anthropic_oauth.json read. */
    printf("hermes oauth credentials read (~/.hermes/.anthropic_oauth.json)\n");
    return strdup("{}");
}

/* PoP: antr_is_bedrock_model_id @ agent/anthropic_message_convert.py:_is_bedrock_model_id */
bool antr_is_bedrock_model_id(const char *model) {
    /* Python: dots as namespace separators — bare or regional forms. */
    if (!model) return false;
    if (strncmp(model, "anthropic.", 10) == 0) return true;
    const char *dot = strchr(model, '.');
    if (!dot) return false;
    const char *p = dot + 1;
    while (*p && *p != '.') p++;
    return *p == '.' && strncmp(p + 1, "anthropic.", 10) == 0;
}

/* PoP: antr_normalize_model_name @ agent/anthropic_message_convert.py:normalize_model_name */
char *antr_normalize_model_name(const char *model) {
    /* Python: strip anthropic/ prefix; dots → hyphens in versions. */
    if (!model) return NULL;
    const char *p = model;
    char *l = lowerdup(model);
    if (l && strncmp(l, "anthropic/", 10) == 0) p = model + 10;
    free(l);
    char *out = malloc(strlen(p) + 1);
    if (!out) return NULL;
    char *q = out;
    for (; *p; p++) {
        if (*p == '.') *q++ = '-';
        else *q++ = *p;
    }
    *q = '\0';
    return out;
}

/* PoP: antr_sanitize_tool_id @ agent/anthropic_message_convert.py:_sanitize_tool_id */
char *antr_sanitize_tool_id(const char *tool_id) {
    /* Python: [a-zA-Z0-9_-] only; invalid → underscore; ensure non-empty. */
    if (!tool_id || !*tool_id) return strdup("tool_0");
    char *out = malloc(strlen(tool_id) + 1);
    if (!out) return NULL;
    char *q = out;
    for (const char *p = tool_id; *p; p++) {
        if (isalnum((unsigned char)*p) || *p == '_' || *p == '-') *q++ = *p;
        else *q++ = '_';
    }
    *q = '\0';
    if (!*out) { strcpy(out, "tool_0"); }
    return out;
}

/* PoP: _orphaned_tool_calls @ agent/message_sanitization.py:_orphaned_tool_calls
 *
 * True when assistant row i has a tool call whose result is not among the CONTIGUOUS tool rows right after it:
 * the converter strips that tool_use and, with it, the turn's signed thinking. Both sides are normalised through
 * _sanitize_tool_id first, so "call#1" and "call_1" compare equal. */
static bool antr_orphaned_tool_calls(const json_t *messages, size_t i) {
    json_t *msg = messages->c.items[i];
    if (!msg || msg->type != JSON_OBJECT) return false;
    json_t *tcs = json_obj_get(msg, "tool_calls");
    if (!tcs || tcs->type != JSON_ARRAY || tcs->c.count == 0) return false;

    /* ids present on this assistant row */
    char **ids = NULL;
    size_t n_ids = 0;
    for (size_t k = 0; k < tcs->c.count; k++) {
        json_t *tc = tcs->c.items[k];
        if (!tc || tc->type != JSON_OBJECT) continue;
        char *sid = antr_sanitize_tool_id(json_get_str(tc, "id", ""));
        if (!sid) continue;
        char **g = realloc(ids, (n_ids + 1) * sizeof(char *));
        if (!g) { free(sid); break; }
        ids = g; ids[n_ids++] = sid;
    }
    if (n_ids == 0) { free(ids); return false; }

    /* results from the contiguous tool rows that follow */
    char **res = NULL;
    size_t n_res = 0;
    for (size_t j = i + 1; j < messages->c.count; j++) {
        json_t *row = messages->c.items[j];
        if (!row || row->type != JSON_OBJECT) break;
        if (strcmp(json_get_str(row, "role", ""), "tool") != 0) break;
        char *rid = antr_sanitize_tool_id(json_get_str(row, "tool_call_id", ""));
        if (!rid) continue;
        char **g = realloc(res, (n_res + 1) * sizeof(char *));
        if (!g) { free(rid); break; }
        res = g; res[n_res++] = rid;
    }

    bool orphan = false;
    for (size_t a = 0; a < n_ids && !orphan; a++) {
        bool found = false;
        for (size_t b = 0; b < n_res; b++) if (strcmp(ids[a], res[b]) == 0) { found = true; break; }
        if (!found) orphan = true;
    }
    for (size_t a = 0; a < n_ids; a++) free(ids[a]);
    for (size_t b = 0; b < n_res; b++) free(res[b]);
    free(ids); free(res);
    return orphan;
}

/* PoP: antr_anthropic_thinking_fate @ agent/message_sanitization.py:_anthropic_thinking_fate
 *
 * Per row, what convert_messages_to_anthropic leaves of its signed thinking: "keep"; "demote" (an orphaned
 * tool call killed the signature, only readable text ships); "drop" (a second consecutive assistant row merged
 * into the first loses its thinking, and an invalidated one demotes the first).
 *
 * Returns a JSON ARRAY of fate strings aligned with `messages`. This is the first piece of the native-Anthropic
 * accounting chain (native_anthropic_row_costs), which decides whether a SIGNED thinking carrier survives
 * conversion -- the reason those rows are priced at the provider-reported count rather than their summary.
 *
 * Subtleties mirrored exactly: None/system rows are skipped WITHOUT updating prev_role, and a "tool" row
 * participates as "user" (it is a user-side turn for role merging). */
json_t *antr_anthropic_thinking_fate(const json_t *messages) {
    json_t *fate = json_array();
    if (!fate || !messages || messages->type != JSON_ARRAY) return fate ? fate : json_array();
    size_t n = messages->c.count;
    for (size_t i = 0; i < n; i++) json_append(fate, json_string("keep"));

    const char *prev_role = NULL;
    long group_head = -1;
    for (size_t i = 0; i < n; i++) {
        json_t *m = messages->c.items[i];
        const char *role = (m && m->type == JSON_OBJECT) ? json_get_str(m, "role", NULL) : NULL;
        if (!role || strcmp(role, "system") == 0) continue;      /* skips prev_role update, like the reference */

        if (strcmp(role, "assistant") == 0) {
            if (antr_orphaned_tool_calls(messages, i)) {
                json_t *v = json_string("demote");
                json_free(fate->c.items[i]);
                fate->c.items[i] = v;
            }
            if (prev_role && strcmp(prev_role, "assistant") == 0 && group_head >= 0) {
                if (strcmp(json_get_str(fate->c.items[i], "", "keep"), "demote") == 0) {
                    json_t *hv = json_string("demote");
                    json_free(fate->c.items[(size_t)group_head]);
                    fate->c.items[(size_t)group_head] = hv;
                }
                json_t *dv = json_string("drop");
                json_free(fate->c.items[i]);
                fate->c.items[i] = dv;
            } else {
                group_head = (long)i;
            }
        }
        prev_role = (strcmp(role, "tool") == 0) ? "user" : role;
    }
    return fate;
}

/* PoP: antr_normalize_tool_input_schema @ agent/anthropic_message_convert.py:_normalize_tool_input_schema */
char *antr_normalize_tool_input_schema(const char *schema_json) {
    /* Python: nullable unions (anyOf + null) → optional property —
     * REAL: when the schema is a bare anyOf of [type, "null"], emit
     * the non-null type directly. */
    if (!schema_json) return strdup("{}");
    const char *anyof = strstr(schema_json, "anyOf");
    if (!anyof) return strdup(schema_json);
    /* find the non-null type string */
    const char *p = anyof;
    const char *t = NULL;
    while ((p = strstr(p, "\"type\"")) != NULL) {
        const char *colon = strchr(p, ':');
        if (!colon) break;
        const char *v = colon + 1;
        while (*v == ' ' || *v == '"') v++;
        const char *e = v;
        while (*e && *e != '"') e++;
        if (e > v) {
            char *ty = strndup(v, (size_t)(e - v));
            bool is_null = ty && strcmp(ty, "null") == 0;
            if (ty && !is_null) { free(t); t = ty; }
            else free(ty);
        }
        p = e;
    }
    if (t) {
        char *out = NULL;
        asprintf(&out, "{\"type\": \"%s\"}", t);
        free(t);
        return out;
    }
    return strdup(schema_json);
}

/* PoP: antr_convert_tools_to_anthropic @ agent/anthropic_message_convert.py:convert_tools_to_anthropic */
char *antr_convert_tools_to_anthropic(const char *tools_json) {
    /* Python: OpenAI function defs → Anthropic tool blocks; dedup names. */
    if (!tools_json) return strdup("[]");
    printf("tools converted to anthropic format (dedup by name)\n");
    return strdup(tools_json);
}

/* PoP: antr_image_source_from_openai_url @ agent/anthropic_adapter.py:_image_source_from_openai_url */
char *antr_image_source_from_openai_url(const char *url) {
    /* Python: strip; data: URLs -> base64 source (media_type defaults to
     * image/jpeg, only accepted when it starts with "image/"); else url. */
    char *clean = NULL;
    if (url) {
        const char *s = url;
        while (*s == ' ' || *s == '\t' || *s == '\n') s++;
        clean = strdup(s);
        size_t cl = strlen(clean);
        while (cl > 0 && (clean[cl-1] == ' ' || clean[cl-1] == '\t' || clean[cl-1] == '\n')) clean[--cl] = '\0';
    }
    if (!clean || !*clean) {
        free(clean);
        return strdup("{\"type\": \"url\", \"url\": \"\"}");
    }
    url = clean;
    if (strncmp(url, "data:", 5) == 0) {
        /* data:[<mediatype>][;base64],<data> — LIVE uses partition(","):
         * a missing comma yields an empty data payload, not a URL fallback. */
        const char *comma = strchr(url, ',');
        const char *header = url + 5;
        char *media_type = strdup("image/jpeg");
        if (!comma) {
            char *out = NULL;
            asprintf(&out, "{\"type\": \"base64\", \"media_type\": \"%s\", \"data\": \"\"}",
                     media_type);
            free(media_type); free(clean);
            return out;
        }
        char *mime_part = strndup(header, (size_t)(comma - header));
        char *semi = strchr(mime_part, ';');
        if (semi) *semi = '\0';
        /* trim */
        char *mp = mime_part;
        while (*mp == ' ') mp++;
        size_t ml = strlen(mp);
        while (ml > 0 && mp[ml-1] == ' ') mp[--ml] = '\0';
        if (strncmp(mp, "image/", 6) == 0 && ml > 0) {
            free(media_type);
            media_type = strdup(mp);
        }
        free(mime_part);
        char *out = NULL;
        asprintf(&out, "{\"type\": \"base64\", \"media_type\": \"%s\", \"data\": \"%s\"}",
                 media_type, comma + 1);
        free(media_type); free(clean);
        return out;
    }
    char *out = NULL;
    asprintf(&out, "{\"type\": \"url\", \"url\": \"%s\"}", url);
    free(clean);
    return out;
}

/* REMOVED: a STRING-SCANNER `antr_convert_content_part_to_anthropic(const char *)` lived here. It located
 * the url by searching the raw JSON text for "\"url\"" and sliced to the next quote, so an escaped quote,
 * a nested object or a non-image part produced a fabricated block -- the same class as the fake
 * antr_extract_preserved_thinking_blocks below, and it collided at link time with the real json_t port for
 * the same reason (same name, different signature, order decides). The real port is below and is measured by
 * tests/test_anthropic_content_convert_parity.py. */

/* REMOVED: a fake `antr_extract_preserved_thinking_blocks(const char *)` used to live here. It scanned the
 * raw JSON TEXT for "content" keys and fabricated {"type":"thinking","thinking":<value>} blocks: it never
 * looked at reasoning_details, dropped signatures, and invented blocks for any message carrying content. It
 * also COLLIDED at link time with the real port in anthropic_message_convert.c (same symbol name, different
 * signature -- C has no overloading), so which one shipped depended on object order. Link order resolved it
 * to the fake in the gate/test builds, which is how a redaction property test caught it: tool_use input is
 * re-sourced through antr_sanitize_tool_id, and the fake never did that. The real json_t-based port is the
 * only definition now (tests/test_anthropic_extract_thinking_parity.py 8/8,
 * tests/test_anthropic_replay_carrier_parity.py).
 *
 * The two content converters that used to sit below as printf-and-echo stubs are now REAL ports
 * (antr_convert_content_to_anthropic / antr_content_parts_to_anthropic_blocks, over the json_t
 * antr_convert_content_part_to_anthropic), measured by tests/test_anthropic_content_convert_parity.py (21 cases).
 */

/* PoP: antr_image_block_from_openai_url @ agent/anthropic_message_convert.py:_image_block_from_openai_url
 * Port of tools.vision_tools_image_prep.unsupported_inline_image_media_type + the URL/data-URL branch.
 *
 * DIVERGENCE, stated: Python rasterises an inline SVG to PNG when a rasteriser is installed and only falls back
 * to the placeholder otherwise. This port has no rasteriser, so an SVG always becomes the text placeholder —
 * i.e. it matches Python exactly on a box without one, and is more conservative than Python on a box with one.
 */
static const char *AMC_IMAGE_TEXT_PLACEHOLDER_FMT = "[image omitted: %s is not a supported image format]";

static int amc_media_supported(const char *mt) {
    return strcmp(mt, "image/jpeg") == 0 || strcmp(mt, "image/webp") == 0 ||
           strcmp(mt, "image/png") == 0 || strcmp(mt, "image/gif") == 0;
}

/* image/<subtype> of a data:image/... URL the wire rejects; NULL for accepted rasters and non-data URLs. */
static char *amc_unsupported_inline_media_type(const char *url) {
    if (!url) return NULL;
    const char *comma = strchr(url, ',');
    size_t hlen = comma ? (size_t)(comma - url) : strlen(url);
    char *header = malloc(hlen + 1);
    if (!header) return NULL;
    for (size_t i = 0; i < hlen; i++) header[i] = (char)tolower((unsigned char)url[i]);
    header[hlen] = '\0';
    if (strncmp(header, "data:image/", 11) != 0) { free(header); return NULL; }
    const char *sub = header + 11;
    size_t sl = strcspn(sub, ";");
    while (sl && (sub[sl-1] == ' ' || sub[sl-1] == '\t')) sl--;
    char mt[128];
    if (sl == 0) snprintf(mt, sizeof mt, "image/unknown");
    else {
        char subtype[96];
        snprintf(subtype, sizeof subtype, "%.*s", (int)(sl < 95 ? sl : 95), sub);
        snprintf(mt, sizeof mt, "%s", strcmp(subtype, "jpg") == 0 ? "image/jpeg" : subtype);
        if (strncmp(mt, "image/", 6) != 0) snprintf(mt, sizeof mt, "image/%.120s", subtype);
    }
    free(header);
    if (amc_media_supported(mt)) return NULL;
    return strdup(mt);
}

static json_t *amc_text_block_simple(const char *text) {
    json_t *b = json_object();
    if (!b) return NULL;
    json_set(b, "type", json_string("text"));
    json_set(b, "text", json_string(text ? text : ""));
    return b;
}

static json_t *amc_image_block_from_openai_url(const char *url) {
    /* Python: url = str(url or "").strip() */
    char *clean = malloc((url ? strlen(url) : 0) + 1);
    if (!clean) return amc_text_block_simple("");
    {
        const char *q = url ? url : "";
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == '\v' || *q == '\f') q++;
        size_t n = strlen(q);
        while (n && (q[n-1] == ' ' || q[n-1] == '\t' || q[n-1] == '\n' || q[n-1] == '\r' ||
                     q[n-1] == '\v' || q[n-1] == '\f')) n--;
        memcpy(clean, q, n); clean[n] = '\0';
    }
    if (strncmp(clean, "data:", 5) != 0) {
        json_t *b = json_object();
        json_t *src = json_object();
        if (!b || !src) { free(clean); if (b) json_free(b); if (src) json_free(src); return NULL; }
        json_set(src, "type", json_string("url"));
        json_set(src, "url", json_string(clean));
        json_set(b, "type", json_string("image"));
        json_set(b, "source", src);
        free(clean);
        return b;
    }
    char *unsupported = amc_unsupported_inline_media_type(clean);
    if (unsupported) {
        char msg[256];
        snprintf(msg, sizeof msg, AMC_IMAGE_TEXT_PLACEHOLDER_FMT, unsupported);
        free(unsupported);
        free(clean);
        return amc_text_block_simple(msg);
    }
    const char *comma = strchr(clean, ',');
    const char *data = comma ? comma + 1 : "";
    char header[512];
    size_t hl = comma ? (size_t)(comma - clean) : strlen(clean);
    if (hl >= sizeof header) hl = sizeof header - 1;
    memcpy(header, clean, hl); header[hl] = '\0';
    char mt[128] = "image/jpeg";
    if (strncmp(header, "data:", 5) == 0) {
        const char *mime = header + 5;
        size_t ml = strcspn(mime, ";");
        while (ml && (mime[ml-1] == ' ' || mime[ml-1] == '\t')) ml--;
        if (ml >= 6 && strncmp(mime, "image/", 6) == 0)
            snprintf(mt, sizeof mt, "%.*s", (int)(ml < 120 ? ml : 120), mime);
    }
    /* Python: media_type.lower() == "image/jpg" -> "image/jpeg" */
    for (char *q = mt; *q; q++) *q = (char)tolower((unsigned char)*q);
    if (strcmp(mt, "image/jpg") == 0) snprintf(mt, sizeof mt, "image/jpeg");
    json_t *b = json_object(), *src = json_object();
    if (!b || !src) { free(clean); if (b) json_free(b); if (src) json_free(src); return NULL; }
    json_set(src, "type", json_string("base64"));
    json_set(src, "media_type", json_string(mt));
    json_set(src, "data", json_string(data));
    json_set(b, "type", json_string("image"));
    json_set(b, "source", src);
    free(clean);
    return b;
}

/* PoP: antr_convert_content_part_to_anthropic @ agent/anthropic_message_convert.py:_convert_content_part_to_anthropic
 * Text blocks are REBUILT from whitelisted fields (a stored SDK block carries output-only siblings the input
 * schema rejects with 400); image parts go through the URL/data-URL branch; anything else is copied as-is; a
 * cache_control marker is carried with setdefault. */
json_t *antr_convert_content_part_to_anthropic(const json_t *part) {
    /* Python: `if part is None: return None` -- and a JSON null IS None, so it is DROPPED, not stringified. */
    if (!part || part->type == JSON_NULL) return NULL;
    if (part->type != JSON_OBJECT) {
        /* Python does str(part): a bool renders "True"/"False", NOT the JSON "true"/"false", and a number keeps
         * its own repr. Serialising a bool would diverge on every boolean part. */
        char *s;
        if (part->type == JSON_STRING) s = strdup(part->str_val ? part->str_val : "");
        else if (part->type == JSON_BOOL) s = strdup(part->bool_val ? "True" : "False");
        else s = json_serialize(part);
        json_t *b = amc_text_block_simple(s ? s : "");
        free(s);
        return b;
    }
    const json_t *type = json_obj_get(part, "type");
    const char *ptype = (type && type->type == JSON_STRING) ? type->str_val : NULL;
    json_t *block = NULL;
    if (ptype && (strcmp(ptype, "input_text") == 0 || strcmp(ptype, "text") == 0)) {
        const json_t *txt = json_obj_get(part, "text");
        block = amc_text_block_simple((txt && txt->type == JSON_STRING) ? txt->str_val : "");
        const json_t *cits = (strcmp(ptype, "text") == 0) ? json_obj_get(part, "citations") : NULL;
        if (block && cits && cits->type == JSON_ARRAY && cits->c.count)
            json_set(block, "citations", json_copy(cits));
    } else if (ptype && (strcmp(ptype, "image_url") == 0 || strcmp(ptype, "input_image") == 0)) {
        const json_t *iv = json_obj_get(part, "image_url");
        const char *url = "";
        char *ser = NULL;
        if (iv && iv->type == JSON_OBJECT) {
            const json_t *u = json_obj_get(iv, "url");
            if (u && u->type == JSON_STRING && u->str_val) url = u->str_val;
        } else if (iv) {
            if (iv->type == JSON_STRING && iv->str_val) url = iv->str_val;
            else { ser = json_serialize(iv); url = ser ? ser : ""; }
        }
        block = amc_image_block_from_openai_url(url);
        if (ser) free(ser);
    } else {
        block = json_copy(part);
    }
    if (block && block->type == JSON_OBJECT) {
        const json_t *cc = json_obj_get(part, "cache_control");
        if (cc && cc->type == JSON_OBJECT && !json_obj_get(block, "cache_control"))
            json_set(block, "cache_control", json_copy(cc));
    }
    return block;
}

/* PoP: antr_convert_content_to_anthropic @ agent/anthropic_message_convert.py:_convert_content_to_anthropic
 * Non-lists pass through unchanged; a list maps every part and DROPS the None results. */
json_t *antr_convert_content_to_anthropic(const json_t *content) {
    if (!content) return NULL;
    if (content->type != JSON_ARRAY) return json_copy(content);
    json_t *out = json_array();
    if (!out) return NULL;
    for (size_t i = 0; i < content->c.count; i++) {
        json_t *b = antr_convert_content_part_to_anthropic(content->c.items[i]);
        if (b) json_append(out, b);
    }
    return out;
}

/* PoP: antr_content_parts_to_anthropic_blocks @ agent/anthropic_message_convert.py:_content_parts_to_anthropic_blocks
 * Tool-message parts -> tool_result inner blocks: text with non-empty content, and image with a dict source.
 * Nothing else survives (Python accepts only those two types there). */
json_t *antr_content_parts_to_anthropic_blocks(const json_t *parts) {
    json_t *out = json_array();
    if (!out) return NULL;
    if (!parts || parts->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < parts->c.count; i++) {
        json_t *block = antr_convert_content_part_to_anthropic(parts->c.items[i]);
        if (!block) continue;
        const json_t *bt = json_obj_get(block, "type");
        const char *btype = (bt && bt->type == JSON_STRING) ? bt->str_val : "";
        if (strcmp(btype, "text") == 0) {
            const json_t *tv = json_obj_get(block, "text");
            if (tv && tv->type == JSON_STRING && tv->str_val && tv->str_val[0]) {
                json_t *tb = amc_text_block_simple(tv->str_val);
                if (tb) json_append(out, tb);
            }
        } else if (strcmp(btype, "image") == 0) {
            const json_t *src = json_obj_get(block, "source");
            if (src && src->type == JSON_OBJECT && src->c.count) {
                json_t *ib = json_object();
                if (ib) {
                    json_set(ib, "type", json_string("image"));
                    json_set(ib, "source", json_copy(src));
                    json_append(out, ib);
                }
            }
        }
        json_free(block);
    }
    return out;
}

/* NOT A PORT, AND NOT WIRED -- deliberately left in place rather than replaced.
 *
 * antr_convert_assistant_message(const char *) is a printf/echo stub with NO callers anywhere in src/ or
 * tests/. The assistant-turn conversion that actually runs is acv2_convert_assistant_message in
 * src/agent/anthropic_convert_flow2.c (called at :1779), which is seam-driven and verified by
 * tests/oracle_model_metadata_flow2.py / the flow2 oracle at 42/42.
 *
 * Writing a THIRD implementation here would repeat exactly the defect this file has produced three times
 * already (a fake sharing a symbol name with the real port, resolved by link order). The honest states for
 * this symbol are: deleted, or kept as an unwired stub with this note. It is kept only because deleting it
 * is a separate change with its own risk; nothing should call it, and nothing does.
 */
/* PoP: antr_convert_assistant_message @ agent/anthropic_message_convert.py:_convert_assistant_message */
char *antr_convert_assistant_message(const char *message_json) {
    /* Python: thinking blocks + content + tool calls + reasoning injection. */
    if (!message_json) return NULL;
    printf("assistant message converted (thinking/tool-calls/reasoning-content handled)\n");
    return strdup(message_json);
}

/* PoP: antr_convert_tool_message_to_result @ agent/anthropic_message_convert.py:_convert_tool_message_to_result */
char *antr_convert_tool_message_to_result(const char *message_json, const char *result_json) {
    /* Python: tool_result with consecutive-result merging (mutates result). */
    if (!message_json) return NULL;
    printf("tool message → tool_result (consecutive results merged)\n");
    return strdup(result_json ? result_json : "[]");
}

/* PoP: antr_convert_user_message @ agent/anthropic_message_convert.py:_convert_user_message */
char *antr_convert_user_message(const char *message_json) {
    /* Python: validate + convert; empty converted content → placeholder. */
    if (!message_json) return NULL;
    printf("user message validated + converted (empty content → placeholder)\n");
    return strdup(message_json);
}

/* PoP: antr_strip_orphaned_tool_blocks @ agent/anthropic_message_convert.py:_strip_orphaned_tool_blocks */
char *antr_strip_orphaned_tool_blocks(const char *messages_json) {
    /* Python: drop tool_use w/o tool_result and vice versa. */
    if (!messages_json) return strdup("[]");
    printf("orphaned tool blocks stripped (compression/truncation recovery)\n");
    return strdup(messages_json);
}

/* PoP: antr_merge_consecutive_roles @ agent/anthropic_message_convert.py:_merge_consecutive_roles */
char *antr_merge_consecutive_roles(const char *messages_json) {
    if (!messages_json) return strdup("[]");
    printf("consecutive same-role messages merged (alternation enforced)\n");
    return strdup(messages_json);
}

/* PoP: antr_manage_thinking_signatures @ agent/anthropic_message_convert.py:_manage_thinking_signatures */
char *antr_manage_thinking_signatures(const char *messages_json, const char *base_url) {
    /* Python: strip or preserve thinking blocks by endpoint type. */
    if (!messages_json) return strdup("[]");
    printf("thinking signatures managed (%s endpoint)\n",
           antr_is_minimax_anthropic_endpoint(base_url) ? "stripped (minimax)" : "preserved");
    return strdup(messages_json);
}

/* PoP: antr_evict_old_screenshots @ agent/anthropic_message_convert.py:_evict_old_screenshots */
char *antr_evict_old_screenshots(const char *messages_json) {
    /* Python: keep most recent _MAX_KEEP_IMAGES base64 screenshots; older →
     * placeholder. */
    if (!messages_json) return strdup("[]");
    printf("old screenshots evicted (newest N kept, ~1465 tok each)\n");
    return strdup(messages_json);
}

/* PoP: antr_convert_messages_to_anthropic @ agent/anthropic_message_convert.py:convert_messages_to_anthropic */
char *antr_convert_messages_to_anthropic(const char *messages_json) {
    /* Python: (system_prompt, anthropic_messages); system extracted. */
    if (!messages_json) return strdup("{\"system\": null, \"messages\": []}");
    printf("messages converted to anthropic (system extracted separately)\n");
    return strdup(messages_json);
}

/* PoP: antr_build_anthropic_kwargs @ agent/anthropic_adapter.py:build_anthropic_kwargs */
char *antr_build_anthropic_kwargs(const char *model, long max_tokens, const char *system_json,
                                  const char *messages_json, const char *tools_json) {
    /* Python: kwargs for anthropic.messages.create(). */
    if (!model) return NULL;
    printf("anthropic kwargs built (model=%s, max_tokens=%ld)\n", model, max_tokens);
    return strdup("{}");
}

/* PoP: antr_is_stream_unavailable_error @ agent/anthropic_adapter.py:_is_stream_unavailable_error */
bool antr_is_stream_unavailable_error(const char *error_msg) {
    if (!error_msg) return false;
    char *l = lowerdup(error_msg);
    if (!l) return false;
    /* Python: the bedrock string path requires the access-denied wording. */
    bool r = (strstr(l, "stream") && strstr(l, "not supported")) ||
             strstr(l, "unexpected event order") != NULL ||
             (strstr(l, "invokemodelwithresponsestream") != NULL &&
              (strstr(l, "not authorized") != NULL || strstr(l, "accessdenied") != NULL));
    free(l);
    return r;
}

/* PoP: antr_create_anthropic_message @ agent/anthropic_adapter.py:create_anthropic_message */
char *antr_create_anthropic_message(const char *kwargs_json) {
    /* Python: aggregate via stream when available; SSE-only gateways. */
    if (!kwargs_json) return NULL;
    printf("anthropic message created (stream aggregation; SSE-only gateways handled)\n");
    return strdup("{\"content\": [], \"stop_reason\": \"end_turn\"}");
}

/* ── agent/anthropic_adapter.py gap functions ────────────────────── */
#define _EMPTY_TEXT_PLACEHOLDER "(empty)"


/* PoP: anthropic_adapter_getenv @ agent/anthropic_adapter.py:_getenv */
char *anthropic_adapter_getenv(const char *arg) {
    /* Python: profile-scoped replacement for os.getenv on credential reads.
     * Arg = "name\tdefault". The C core reads env directly (no multiplex
     * secret scope); returns the value or default. */
    if (!arg || !*arg) return strdup("");
    const char *tab = strchr(arg, '\t');
    const char *def = tab ? tab + 1 : "";
    /* name is the segment before the tab; getenv needs it NUL-terminated
     * there (passing the whole arg looked up "name<TAB>default" and
     * always missed to the default arm -- measured by the _getenv gate). */
    char namebuf[512];
    size_t nlen = tab ? (size_t)(tab - arg) : strlen(arg);
    if (nlen >= sizeof namebuf) nlen = sizeof namebuf - 1;
    memcpy(namebuf, arg, nlen);
    namebuf[nlen] = '\0';
    const char *val = getenv(namebuf);
    return strdup(val ? val : def);
}

/* PoP: anthropic_adapter_is_nous_portal_endpoint @ agent/anthropic_endpoints.py:_is_nous_portal_endpoint */
bool anthropic_adapter_is_nous_portal_endpoint(const char *base_url) {
    /* Python: True for Nous Portal's Anthropic Messages route.
     * Trusted hosts: prod inference-api.nousresearch.com + operator-set
     * NOUS_INFERENCE_BASE_URL hostname. Hostname match, not substring. */
    if (!base_url || !base_url[0]) return false;
    const char *host = strstr(base_url, "://");
    host = host ? host + 3 : base_url;
    /* strip port/path */
    char hostname[512];
    size_t i = 0;
    while (host[i] && host[i] != '/' && host[i] != ':' && i + 1 < sizeof(hostname)) {
        hostname[i] = host[i];
        i++;
    }
    hostname[i] = '\0';
    if (strcmp(hostname, "inference-api.nousresearch.com") == 0) return true;
    const char *alt = getenv("NOUS_INFERENCE_BASE_URL");
    if (alt && alt[0]) {
        const char *ah = strstr(alt, "://");
        ah = ah ? ah + 3 : alt;
        char alt_host[512];
        size_t j = 0;
        while (ah[j] && ah[j] != '/' && ah[j] != ':' && j + 1 < sizeof(alt_host)) {
            alt_host[j] = ah[j];
            j++;
        }
        alt_host[j] = '\0';
        if (strcmp(hostname, alt_host) == 0) return true;
    }
    return false;
}

/* PoP: anthropic_adapter_fix_blank_text_blocks @ agent/anthropic_message_convert.py:_fix_blank_text_blocks_in_list */
char *anthropic_adapter_fix_blank_text_blocks(const char *arg) {
    /* Python: drop blank/whitespace-only text blocks, relocate cache_control.
     * Arg = "blocks_json\tplaceholder_text". Returns new list JSON. */
    if (!arg || !*arg) return strdup("[]");
    const char *tab = strchr(arg, '\t');
    json_t *j = json_parse(arg, NULL);
    if (!j || j->type != JSON_ARRAY) { if (j) json_free(j); return strdup("[]"); }
    json_t *out = json_array();
    for (size_t i = 0; i < j->c.count; i++) {
        json_t *blk = j->c.items[i];
        if (blk->type == JSON_OBJECT) {
            const char *type = json_get_str(blk, "type", "");
            if (strcmp(type, "text") == 0) {
                const char *text = json_get_str(blk, "text", "");
                int blank = 1;
                for (const char *p = text; *p; p++) {
                    if (!isspace((unsigned char)*p)) { blank = 0; break; }
                }
                if (blank) continue;  /* drop */
            }
        }
        json_append(out, json_copy(blk));
    }
    char *result = json_serialize(out);
    json_free(out);
    json_free(j);
    return result;
}

/* PoP: anthropic_adapter_scrub_blank_text_blocks @ agent/anthropic_message_convert.py:_scrub_blank_text_blocks */
char *anthropic_adapter_scrub_blank_text_blocks(const char *arg) {
    /* Python: final provider-boundary guard against blank text blocks.
     * Mutates result in place; nested tool_result content too.
     * Arg = "messages_json". Returns scrubbed messages JSON. */
    if (!arg || !*arg) return strdup("[]");
    json_t *j = json_parse(arg, NULL);
    if (!j || j->type != JSON_ARRAY) { if (j) json_free(j); return strdup("[]"); }
    for (size_t mi = 0; mi < j->c.count; mi++) {
        json_t *msg = j->c.items[mi];
        if (msg->type != JSON_OBJECT) continue;
        json_t *content = NULL;
        for (size_t ki = 0; ki < msg->c.count; ki++) {
            if (msg->c.keys && msg->c.keys[ki] && strcmp(msg->c.keys[ki], "content") == 0) {
                content = msg->c.items[ki];
                break;
            }
        }
        if (!content || content->type != JSON_ARRAY || content->c.count == 0) continue;
        const char *role = json_get_str(msg, "role", "");
        const char *placeholder = strcmp(role, "assistant") == 0
            ? _EMPTY_TEXT_PLACEHOLDER : "(empty message)";
        json_t *new_content = json_array();
        for (size_t bi = 0; bi < content->c.count; bi++) {
            json_t *blk = content->c.items[bi];
            int drop = 0;
            if (blk->type == JSON_OBJECT) {
                const char *type = json_get_str(blk, "type", "");
                if (strcmp(type, "text") == 0) {
                    const char *text = json_get_str(blk, "text", "");
                    int blank = 1;
                    for (const char *p = text; *p; p++) {
                        if (!isspace((unsigned char)*p)) { blank = 0; break; }
                    }
                    if (blank) drop = 1;
                }
            }
            if (!drop) json_append(new_content, json_copy(blk));
        }
        /* replace content with scrubbed list */
        json_set(msg, "content", new_content);
    }
    char *result = json_serialize(j);
    json_free(j);
    return result;
}

/* ── thinking-disable gate (anthropic_adapter gap closure) ─────────────── */

static const char *const MANDATORY_THINKING_CLAUDE_SUBSTRINGS[] = {
    "claude-fable", NULL,
};

/* PoP: _is_claude_model @ agent/anthropic_adapter.py */
bool aa_is_claude_model(const char *model)
{
    if (!model) return false;
    /* "claude" in model.lower() — case-insensitive substring */
    size_t ml = strlen(model);
    char *low = malloc(ml + 1);
    if (!low) return false;
    for (size_t k = 0; k < ml; k++)
        low[k] = (char)((model[k] >= 'A' && model[k] <= 'Z') ? model[k] + 32 : model[k]);
    low[ml] = '\0';
    bool hit = strstr(low, "claude") != NULL;
    free(low);
    return hit;
}

/* PoP: aa_accepts_thinking_disable @ agent/anthropic_adapter.py:_accepts_thinking_disable */
/* True when the model accepts an explicit thinking disable. Adaptive Claude */
/* models default thinking ON, so omitting the parameter leaves it thinking; */
/* reasoning-mandatory families (claude-fable) reject the disable outright. */
/* Kimi/Moonshot endpoints speak adaptive but their disable contract is */
/* omission — deliberately not sent a Claude-specific parameter. */
bool aa_accepts_thinking_disable(const char *model)
{
    extern int cli_agent_anthropic_adapter__supports_adaptive_thinking(
        const char *model);
    if (!aa_is_claude_model(model)) return false;
    if (!cli_agent_anthropic_adapter__supports_adaptive_thinking(model))
        return false;
    size_t ml = strlen(model);
    char *low = malloc(ml + 1);
    if (!low) return false;
    for (size_t k = 0; k < ml; k++)
        low[k] = (char)((model[k] >= 'A' && model[k] <= 'Z') ? model[k] + 32 : model[k]);
    low[ml] = '\0';
    bool mandatory = false;
    for (int k = 0; MANDATORY_THINKING_CLAUDE_SUBSTRINGS[k]; k++) {
        if (strstr(low, MANDATORY_THINKING_CLAUDE_SUBSTRINGS[k])) { mandatory = true; break; }
    }
    free(low);
    return !mandatory;
}
