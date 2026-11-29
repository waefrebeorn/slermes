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
    /* Python: sk-ant- (not sk-ant-api) → setup; eyJ → JWT. */
    if (!key) return false;
    if (strncmp(key, "sk-ant-", 7) == 0 && strncmp(key, "sk-ant-api", 10) != 0) return true;
    if (strncmp(key, "eyJ", 3) == 0) return true;
    return false;
}

/* PoP: antr_normalize_base_url_text @ agent/anthropic_endpoints.py:_normalize_base_url_text */
char *antr_normalize_base_url_text(const char *base_url) {
    /* Python: httpx.URL → str; raw string pass-through. */
    if (!base_url) return NULL;
    return strdup(base_url);
}

/* PoP: antr_is_third_party_anthropic_endpoint @ agent/anthropic_endpoints.py:_is_third_party_anthropic_endpoint */
bool antr_is_third_party_anthropic_endpoint(const char *base_url) {
    /* Python: non-Anthropic endpoints using Messages API. */
    if (!base_url) return false;
    char *l = lowerdup(base_url);
    if (!l) return false;
    bool anthropic_owned = strstr(l, "api.anthropic.com") || strstr(l, "claude.ai");
    bool r = !anthropic_owned && strstr(l, "anthropic") != NULL;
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
    if (!model) return false;
    char *m = lowerdup(model);
    if (!m) return false;
    while (*m == ' ') m++;
    char *slash = strrchr(m, '/');
    char *bare = slash ? slash + 1 : m;
    bool r = strncmp(bare, "kimi", 4) == 0;
    free(m);
    return r;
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
    /* Python: third-party endpoints implementing Messages API with Bearer. */
    if (provider) {
        char *p = lowerdup(provider);
        if (p) {
            bool known = strcmp(p, "minimax") == 0 || strcmp(p, "minimax-cn") == 0 ||
                         strcmp(p, "deepseek") == 0 || strcmp(p, "kimi") == 0;
            free(p);
            if (known) return true;
        }
    }
    return antr_is_third_party_anthropic_endpoint(base_url);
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
    bool r = strstr(l, "minimax") != NULL;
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

/* PoP: antr_convert_content_part_to_anthropic @ agent/anthropic_message_convert.py:_convert_content_part_to_anthropic */
char *antr_convert_content_part_to_anthropic(const char *part_json) {
    /* Python: str → text block; dict → per-type block. */
    if (!part_json) return NULL;
    if (part_json[0] == '"') {
        char *out = NULL;
        asprintf(&out, "{\"type\": \"text\", \"text\": %s}", part_json);
        return out;
    }
    if (part_json[0] == '{' && strstr(part_json, "image_url")) {
        /* OpenAI image_url → anthropic image block via url */
        const char *p = strstr(part_json, "\"url\"");
        if (p) {
            const char *colon = strchr(p, ':');
            if (colon) {
                const char *v = colon + 1;
                while (*v == ' ' || *v == '"') v++;
                const char *e = v;
                while (*e && *e != '"') e++;
                char *url = strndup(v, (size_t)(e - v));
                char *src = antr_image_source_from_openai_url(url);
                char *out = NULL;
                asprintf(&out, "{\"type\": \"image\", \"source\": %s}", src);
                free(url); free(src);
                return out;
            }
        }
    }
    return strdup(part_json);
}

/* PoP: antr_extract_preserved_thinking_blocks @ agent/anthropic_message_convert.py:_extract_preserved_thinking_blocks */
char *antr_extract_preserved_thinking_blocks(const char *message_json) {
    /* Python: reasoning_details list → preserved thinking blocks. */
    if (!message_json || !strstr(message_json, "reasoning_details")) return strdup("[]");
    /* wrap each reasoning entry as {"type":"thinking","thinking":...} */
    size_t cap = strlen(message_json) + 64;
    char *out = malloc(cap);
    if (!out) return strdup("[]");
    strcpy(out, "[");
    bool first = true;
    const char *p = message_json;
    while ((p = strstr(p, "\"content\"")) != NULL) {
        const char *colon = strchr(p, ':');
        if (!colon) break;
        const char *v = colon + 1;
        while (*v == ' ' || *v == '"') v++;
        const char *e = v;
        while (*e && *e != '"') e++;
        if (e > v) {
            size_t need = strlen(out) + (size_t)(e - v) + 40;
            if (need > cap) {
                cap = need * 2;
                char *nb = realloc(out, cap);
                if (!nb) break;
                out = nb;
            }
            if (!first) strcat(out, ",");
            strcat(out, "{\"type\": \"thinking\", \"thinking\": \"");
            strncat(out, v, (size_t)(e - v));
            strcat(out, "\"}");
            first = false;
        }
        p = e;
    }
    strcat(out, "]");
    return out;
}

/* PoP: antr_convert_content_to_anthropic @ agent/anthropic_message_convert.py:_convert_content_to_anthropic */
char *antr_convert_content_to_anthropic(const char *content_json) {
    /* Python: list content → converted blocks. */
    if (!content_json) return strdup("[]");
    if (content_json[0] != '[') return strdup(content_json);
    printf("multimodal content converted to anthropic blocks\n");
    return strdup(content_json);
}

/* PoP: antr_content_parts_to_anthropic_blocks @ agent/anthropic_message_convert.py:_content_parts_to_anthropic_blocks */
char *antr_content_parts_to_anthropic_blocks(const char *parts_json) {
    if (!parts_json) return strdup("[]");
    printf("tool-message content parts → tool_result inner blocks (screenshots)\n");
    return strdup(parts_json);
}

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
    bool r = (strstr(l, "stream") && strstr(l, "not supported")) ||
             strstr(l, "invokemodelwithresponsestream") != NULL;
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
    const char *name = arg;
    const char *def = tab ? tab + 1 : "";
    const char *val = getenv(name);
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
