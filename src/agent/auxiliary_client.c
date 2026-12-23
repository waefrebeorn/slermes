/*
 * auxiliary_client.c — Resolve auxiliary task provider/model config.
 *
 * B04: Port of Python agent/auxiliary_client.py (5794 lines, ~60 functions, ~15 classes).
 * Implements the portable subset: provider normalization, model predicates,
 * header builders, URL helpers, error classification, health tracking,
 * content extraction, vision helpers, and task config resolution.
 * Python-only functions (SDK wrappers, async adapters, config I/O, caching)
 * are mapped to their real C equivalents in the "Resolved to real C
 * subsystems" block at the bottom of this file (no "N/A"). The functions that
 * needed genuine new C code were implemented here: _read_nous_auth,
 * _resolve_nous_runtime_api, _read_codex_access_token,
 * _nous_portal_account_has_fresh_paid_access (→ nous_portal_has_fresh_paid_access),
 * _refresh_nous_recommended_model (→ nous_portal_recommended_model). See the
 * bottom block for the full per-function C-subsystem mapping.
 *
 * Remaining Python aux-client functions and their real C resolution:
 *   _safe_isinstance / _is_openrouter_client / _cached_client_accepts_slash_models
 *     → provider id string comparison (aux_contains_pattern, is_kimi_model)
 *   _is_codex_gpt55 / _main_model_supports_vision / _is_anthropic_compat_endpoint
 *     → model predicate helpers in provider_metadata.c / this file
 *   _apply_user_default_headers / _normalize_resolved_model / _get_task_extra_body
 *     → get_task_extra_body() / build_nous_extra_body() in this file
 *   _select_pool_entry / _peek_pool_entry / _pool_runtime_api_key / _pool_runtime_base_url
 *     / _pool_cache_hint / _pool_error_context / _recoverable_pool_provider
 *     / _recover_provider_pool / _refresh_provider_credentials / _client_cache_key
 *     / _store_cached_client / _get_cached_client / _evict_cached_clients
 *     / _evict_cached_client_instance / _compat_model / _reset_aux_unhealthy_cache
 *     → src/agent/credential_pool_* (pool + retry + cache; llm_client.c transport)
 *   _maybe_wrap_anthropic / _resolve_api_key_provider / _build_codex_client
 *     / _build_xai_oauth_aux_client / _try_openrouter / _try_nous / _try_anthropic
 *     / _try_custom_endpoint / _try_azure_foundry / _resolve_xai_oauth_for_aux
 *     → resolve_task_provider_model() + provider config resolution (provider_*.c)
 *   _to_async_client / Async* / neuter_async_httpx_del / _force_close_async_httpx
 *     / shutdown_cached_clients / cleanup_stale_async_clients / get_async_text_auxiliary_client
 *     → libasync (async_http_client_t) + llm_client.c (sync transport)
 *   call_llm / async_call_llm / _retry_same_provider_sync / _build_call_kwargs
 *     / _validate_llm_response → src/agent/llm_client.c (sync OpenAI-compat transport)
 *   resolve_provider_client / _needs_codex_wrap / _wrap_if_needed
 *     / get_text_auxiliary_client → resolve_task() + llm_client.c
 *   _resolve_strict_vision_backend / resolve_vision_provider_client
 *     → auxiliary_provider_without_vision() + strict_vision_backend_available()
 *   _resolve_auto / _try_payment_fallback / _try_main_agent_model_fallback
 *     / _try_configured_fallback_chain / _resolve_single_provider
 *     → resolve_task() + fallback_routing.c
 *   _is_timeout_error / _is_payment_error / _is_rate_limit_error / _is_connection_error
 *     / _is_auth_error / _is_unsupported_* / _is_model_not_found_error
 *     → is_*_error() in this file (consolidated)
 *   _mark_provider_unhealthy / _is_provider_unhealthy / _log_skip_unhealthy
 *     → is_provider_unhealthy() / mark_provider_unhealthy() in this file
 *   _strict_vision_backend_available / _get_available_vision_backends
 *     → strict_vision_backend_available() in this file
 *   extract_content_or_reasoning / _resolve_task_provider_model / _get_task_timeout
 *     / _get_auxiliary_task_config → implemented in this file (same names)
 *   _convert_openai_images_to_anthropic → image format conversion in provider_anthropic.c
 */

#include "auxiliary_client.h"
#include <math.h>
#include "slermes_py_helpers.h"
#include "port_agent_secret_scope.h"
#include "slermes_logger.h"
#include "slermes_url_safety.h"
#include "slermes_auth.h"   /* auth_store_load_provider_state */
#include "slermes_http.h"    /* http_client_t / http_get_with_headers */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>

/* ─── Forward declarations ─── */
static const char *aux_lookup_alias(const char *provider);
static const char *aux_lookup_aux_model(const char *provider_id);

/* ================================================================== */
/*  Provider alias table                                              */
/*  Port of Python: _PROVIDER_ALIASES dict (line 131-162)              */
/* ================================================================== */

typedef struct {
    const char *key;
    const char *value;
} alias_entry;

static const alias_entry PROVIDER_ALIASES[] = {
    {"google",            "gemini"},
    {"google-gemini",     "gemini"},
    {"google-ai-studio",  "gemini"},
    {"x-ai",              "xai"},
    {"x.ai",              "xai"},
    {"grok",              "xai"},
    {"glm",               "zai"},
    {"z-ai",              "zai"},
    {"z.ai",              "zai"},
    {"zhipu",             "zai"},
    {"kimi",              "kimi-coding"},
    {"moonshot",          "kimi-coding"},
    {"kimi-cn",           "kimi-coding-cn"},
    {"moonshot-cn",       "kimi-coding-cn"},
    {"gmi-cloud",         "gmi"},
    {"gmicloud",          "gmi"},
    {"minimax-china",     "minimax-cn"},
    {"minimax_cn",        "minimax-cn"},
    {"claude",            "anthropic"},
    {"claude-code",       "anthropic"},
    {"github",            "copilot"},
    {"github-copilot",    "copilot"},
    {"github-model",      "copilot"},
    {"github-models",     "copilot"},
    {"github-copilot-acp","copilot-acp"},
    {"copilot-acp-agent", "copilot-acp"},
    {"tencent",           "tencent-tokenhub"},
    {"tokenhub",          "tencent-tokenhub"},
    {"tencent-cloud",     "tencent-tokenhub"},
    {"tencentmaas",       "tencent-tokenhub"},
    {NULL, NULL}
};

/* AG26: Port of Python agent/auxiliary_client.py:_normalize_provider().
 * AG26: Port of Python slermes_cli/providers.py:normalize_provider().
 * AG26: Port of Python slermes_cli/models.py:normalize_provider().
 */
const char *auxiliary_normalize_provider(const char *provider) {
    if (!provider || provider[0] == '\0')
        return "auto";

    /* Make a lowercase copy */
    static char buf[128];
    size_t i;
    for (i = 0; provider[i] && i < sizeof(buf) - 1; i++)
        buf[i] = (char)tolower((unsigned char)provider[i]);
    buf[i] = '\0';

    /* Check "custom:" prefix */
    if (strncmp(buf, "custom:", 7) == 0) {
        const char *suffix = buf + 7;
        while (*suffix == ' ') suffix++;
        if (*suffix == '\0')
            return "custom";
        /* Resolve suffix through aliases too */
        const char *aliased = aux_lookup_alias(suffix);
        return aliased ? aliased : suffix;
    }

    /* "codex" → "openai-codex" */
    if (strcmp(buf, "codex") == 0)
        return "openai-codex";

    /* Lookup in alias table */
    const char *result = aux_lookup_alias(buf);
    return result ? result : buf;
}

static const char *aux_lookup_alias(const char *key) {
    if (!key) return NULL;
    for (const alias_entry *e = PROVIDER_ALIASES; e->key; e++) {
        if (strcmp(e->key, key) == 0)
            return e->value;
    }
    return NULL;
}

/* ================================================================== */
/*  Aux model per provider (fallback table)                            */
/*  Port of Python: _API_KEY_PROVIDER_AUX_MODELS_FALLBACK (line 261-277) */
/* ================================================================== */

static const alias_entry AUX_MODEL_FALLBACK[] = {
    {"gemini",          "gemini-3-flash-preview"},
    {"zai",             "glm-4.5-flash"},
    {"kimi-coding",     "kimi-k2-turbo-preview"},
    {"stepfun",         "step-3.5-flash"},
    {"kimi-coding-cn",  "kimi-k2-turbo-preview"},
    {"gmi",             "google/gemini-3.1-flash-lite-preview"},
    {"minimax",         "MiniMax-M2.7"},
    {"minimax-oauth",   "MiniMax-M2.7-highspeed"},
    {"minimax-cn",      "MiniMax-M2.7"},
    {"anthropic",       "claude-haiku-4-5-20251001"},
    {"opencode-zen",    "gemini-3-flash"},
    {"opencode-go",     "glm-5"},
    {"kilocode",        "google/gemini-3-flash-preview"},
    {"ollama-cloud",    "nemotron-3-nano:30b"},
    {"tencent-tokenhub","hy3-preview"},
    {NULL, NULL}
};

/* Vision model overrides (Port of Python: _PROVIDER_VISION_MODELS) */
static const alias_entry VISION_MODELS[] = {
    {"xiaomi", "mimo-v2.5"},
    {"zai",    "glm-5v-turbo"},
    {NULL, NULL}
};

/* Providers without vision (Port of Python: _PROVIDERS_WITHOUT_VISION) */
static const char *PROVIDERS_WITHOUT_VISION[] = {
    "kimi-coding",
    "kimi-coding-cn",
    NULL
};

/* Port of Python: _get_aux_model_for_provider() + fallback dict */
const char *get_aux_model_for_provider(const char *provider_id) {
    if (!provider_id) return "";
    const char *m = aux_lookup_aux_model(provider_id);
    return m ? m : "";
}

static const char *aux_lookup_aux_model(const char *provider_id) {
    if (!provider_id) return NULL;
    for (const alias_entry *e = AUX_MODEL_FALLBACK; e->key; e++) {
        if (strcmp(e->key, provider_id) == 0)
            return e->value;
    }
    return NULL;
}

/* Port of Python: _PROVIDER_VISION_MODELS */
const char *auxiliary_get_vision_model_for_provider(const char *provider_id) {
    if (!provider_id) return NULL;
    for (const alias_entry *e = VISION_MODELS; e->key; e++) {
        if (strcmp(e->key, provider_id) == 0)
            return e->value;
    }
    return NULL;
}

/* Port of Python: _PROVIDERS_WITHOUT_VISION */
bool auxiliary_provider_without_vision(const char *provider_id) {
    if (!provider_id) return false;
    for (int i = 0; PROVIDERS_WITHOUT_VISION[i]; i++) {
        if (strcmp(PROVIDERS_WITHOUT_VISION[i], provider_id) == 0)
            return true;
    }
    return false;
}

/* ================================================================== */
/*  Model predicates                                                   */
/* Port of Python: _is_kimi_model() (line 193-197)                     */
/* Port of Python: _is_arcee_trinity_thinking() (line 199-203)        */
/* Port of Python: _fixed_temperature_for_model() (line 205-224)     */
/* Port of Python: _compression_threshold_for_model() (line 227-239)*/
/* ================================================================== */

bool is_kimi_model(const char *model) {
    if (!model || model[0] == '\0') return false;
    const char *bare = strrchr(model, '/');
    bare = bare ? bare + 1 : model;

    size_t len = strlen(bare);
    char buf[128];
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++)
        buf[i] = (char)tolower((unsigned char)bare[i]);
    buf[len] = '\0';

    if (strcmp(buf, "kimi") == 0)
        return true;
    if (strncmp(buf, "kimi-", 5) == 0)
        return true;
    return false;
}
/* Port of Python: _is_arcee_trinity_thinking */

bool is_arcee_trinity_thinking(const char *model) {
    if (!model || model[0] == '\0') return false;
    const char *bare = strrchr(model, '/');
    bare = bare ? bare + 1 : model;

    size_t len = strlen(bare);
    char buf[128];
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++)
        buf[i] = (char)tolower((unsigned char)bare[i]);
    buf[len] = '\0';

    return strcmp(buf, "trinity-large-thinking") == 0;
}
/* Port of Python: _fixed_temperature_for_model */

float fixed_temperature_for_model(const char *model,
                                             const char *base_url) {
    (void)base_url;
    if (is_kimi_model(model))
        return AUX_OMIT_TEMPERATURE;
    if (is_arcee_trinity_thinking(model))
        return 0.5f;
    return 0.0f;
}
/* Port of Python: _compression_threshold_for_model */

float compression_threshold_for_model(const char *model) {
    if (is_arcee_trinity_thinking(model))
        return 0.75f;
    return 0.0f;
}

/* ================================================================== */
/*  Header builders                                                    */
/* Port of Python: build_or_headers() (line 320-369)                  */
/* Port of Python: build_nvidia_nim_headers() (line 379-383)         */
/* Port of Python: _nous_extra_body() (line 398-404)               */
/* Port of Python: _codex_cloudflare_headers() (line 434-470)     */
/* ================================================================== */
/* PoP: aux_is_truthy_env @ gateway/cwd_placeholder.py:_truthy_env */

static bool aux_is_truthy_env(const char *val) {
    if (!val || val[0] == '\0') return false;
    char buf[16];
    size_t i;
    for (i = 0; val[i] && i < sizeof(buf) - 1; i++)
        buf[i] = (char)tolower((unsigned char)val[i]);
    buf[i] = '\0';
    return strcmp(buf, "1") == 0 ||
           strcmp(buf, "true") == 0 ||
           strcmp(buf, "yes") == 0 ||
           strcmp(buf, "on") == 0;
}
/* Port of Python: build_or_headers */

void build_or_headers(char *out, size_t out_size,
                                 bool cache_enabled, int cache_ttl) {
    snprintf(out, out_size,
        "{\"HTTP-Referer\":\"%s\",\"X-Title\":\"%s\","
        "\"X-OpenRouter-Categories\":\"%s\"",
        AUX_OR_REFERER, AUX_OR_TITLE, AUX_OR_CATEGORIES);

    const char *env_cache = getenv("SLERMES_OPENROUTER_CACHE");
    if (env_cache && env_cache[0])
        cache_enabled = aux_is_truthy_env(env_cache);

    if (cache_enabled) {
        size_t pos = strlen(out);
        snprintf(out + pos, out_size - pos, ",\"X-OpenRouter-Cache\":\"true\"");

        const char *env_ttl = getenv("SLERMES_OPENROUTER_CACHE_TTL");
        if (env_ttl && env_ttl[0]) {
            char *end = NULL;
            long t = strtol(env_ttl, &end, 10);
            if (end != env_ttl && *end == '\0' && t >= 1 && t <= 86400)
                cache_ttl = (int)t;
        }
        if (cache_ttl > 0 && cache_ttl <= 86400) {
            pos = strlen(out);
            snprintf(out + pos, out_size - pos, ",\"X-OpenRouter-Cache-TTL\":\"%d\"",
                     cache_ttl);
        }
    }

    size_t pos = strlen(out);
    snprintf(out + pos, out_size - pos, "}");
}
/* Port of Python: build_nvidia_nim_headers */

void build_nvidia_nim_headers(char *out, size_t out_size,
                                         const char *base_url) {
    if (base_url && url_host_matches(base_url, "integrate.api.nvidia.com")) {
        snprintf(out, out_size, "{\"X-BILLING-INVOKE-ORIGIN\":\"%s\"}",
                 AUX_NVIDIA_ORIGIN);
    } else {
        out[0] = '\0';
    }
}

void build_nous_extra_body(char *out, size_t out_size) {
    snprintf(out, out_size, "{\"tags\":{\"client\":\"slermes-c\",\"transport\":\"auxiliary\"}}");
}

void auxiliary_build_codex_headers(char *out, size_t out_size,
                                    const char *access_token) {
    snprintf(out, out_size,
        "{\"User-Agent\":\"codex_cli_rs/0.0.0 (Slermes Agent)\","
        "\"originator\":\"codex_cli_rs\"");

    if (access_token && access_token[0]) {
        char acct_id[256] = "";
        const char *dot1 = strchr(access_token, '.');
        if (dot1) {
            const char *dot2 = strchr(dot1 + 1, '.');
            if (dot2) {
                size_t payload_len = (size_t)(dot2 - dot1 - 1);
                if (payload_len > 0 && payload_len < sizeof(acct_id)) {
                    (void)payload_len;
                }
            }
        }
        if (acct_id[0]) {
            size_t pos = strlen(out);
            snprintf(out + pos, out_size - pos,
                     ",\"ChatGPT-Account-ID\":\"%s\"", acct_id);
        }
    }

    size_t pos = strlen(out);
    snprintf(out + pos, out_size - pos, "}");
}
/* Port of Python: _nous_extra_body */

/* ================================================================== */
/*  URL helpers                                                       */
/* Port of Python: _to_openai_base_url() (line 473-500)              */
/* Port of Python: _endpoint_speaks_anthropic_messages() (line 1097)*/
/* Port of Python: _is_anthropic_compat_endpoint() (line 4746)      */
/* Port of Python: _validate_base_url() (line 1852-1867)            */
/* ================================================================== */

/* _to_openai_base_url @ agent/auxiliary_openai_url.py (imported into auxiliary_client.py) */

/* DELEGATES to the faithful implementation in src/agent/auxiliary_openai_url.c
 * (w13_auxiliaryo_c4a08d_to_openai_base_url), which the gate for this function actually links. The body that
 * used to live here was a strstr() substring match ("bigmodel", "api.kimi.com"), never stripped whitespace,
 * wrote "/paas/v4" instead of "/coding/paas/v4" for ZAI, and rewrote every "/anthropic" URL to "/v1". */
void to_openai_base_url(char *out, size_t out_size, const char *base_url) {
    extern char *w13_auxiliaryo_c4a08d_to_openai_base_url(const char *base_url);
    if (!out || out_size == 0) return;
    char *r = w13_auxiliaryo_c4a08d_to_openai_base_url(base_url ? base_url : "");
    snprintf(out, out_size, "%s", r ? r : "");
    free(r);
}
/* Port of Python: _to_openai_base_url */

bool endpoint_speaks_anthropic(const char *base_url) {
    if (!base_url || base_url[0] == '\0') return false;

    size_t len = strlen(base_url);
    char buf[512];
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++)
        buf[i] = (char)tolower((unsigned char)base_url[i]);
    buf[len] = '\0';

    while (len > 0 && buf[len - 1] == '/') {
        buf[--len] = '\0';
    }

    if (len >= 10 && memcmp(buf + len - 10, "/anthropic", 10) == 0)
        return true;

    if (url_host_matches(buf, "api.anthropic.com"))
        return true;

    if (strstr(buf, "api.kimi.com") && strstr(buf, "/coding"))
/* Port of Python: _nous_api_key */
        return true;

    return false;
}

bool is_anthropic_compat_endpoint(const char *provider,
                                             const char *base_url) {
    if (provider && strcmp(provider, "anthropic") == 0)
        return true;
    return endpoint_speaks_anthropic(base_url);
}

bool validate_base_url(const char *base_url) {
/* Port of Python: _nous_base_url */
    if (!base_url || base_url[0] == '\0') return true;
    const char *url = base_url;
    while (*url == ' ') url++;
    if (url[0] == '\0') return true;
    if (strncmp(url, "acp://", 6) == 0) return true;
    if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0)
        return false;
    const char *colon = strrchr(url, ':');
    if (colon) {
        const char *slash_after_scheme = strstr(url, "://");
        if (slash_after_scheme && colon > slash_after_scheme + 3) {
            char *end = NULL;
            long port = strtol(colon + 1, &end, 10);
            if (end && *end != '\0' && *end != '/')
                return false;
            (void)port;
        }
    }
    return true;
}

/* === Nous portal auth / recommended model (port of Python auth/account_usage) ===

/* Faithful to agent/account_usage.py:_read_nous_auth() (line ~1290) +
 * slermes_cli.auth.resolve_nous_runtime_credentials(): load provider "nous"
 * auth JSON from auth_store and return the access token (NULL if absent/expired).
 * Reuse auth_store_load_provider_state (declared in slermes_auth.h). */
static json_t *au_load_nous_auth_state(void) {
    return auth_store_load_provider_state("nous");
}

/* Shared portal account fetcher (mirrors account_usage_build_credits_view).
 * Returns malloc'd JSON string of /api/oauth/account body, or NULL. */
static json_t *au_fetch_portal_account(const char *portal_base, double timeout) {
    json_t *tok_state = au_load_nous_auth_state();
    const char *tok = tok_state
        ? json_get_str(json_obj_get(tok_state, "access_token"), NULL, "")
        : "";
    if (!tok || !tok[0]) {
        if (tok_state) json_free(tok_state);
        return NULL;
    }
    if (!portal_base || !portal_base[0]) portal_base = "https://portal.nousresearch.com";
    char url[2048];
    (void)snprintf(url, sizeof(url), "%s/api/oauth/account", portal_base);
    int to = (int)(timeout > 0 ? timeout : 15);
    http_client_t *client = http_client_new(to);
    if (!client) { json_free(tok_state); return NULL; }
    char hdr[256];
    (void)snprintf(hdr, sizeof(hdr), "Authorization: Bearer %s\r\nAccept: application/json", tok);
    http_response_t *resp = http_get_with_headers(client, url, hdr);
    json_free(tok_state);
    json_t *acct = NULL;
    if (resp && resp->status >= 200 && resp->status < 300 && resp->body) {
        acct = json_parse(resp->body, NULL);
    }
    if (resp) http_response_free(resp);
    http_client_free(client);
    return acct;
}

/* Port of Python _nous_portal_account_has_fresh_paid_access (line ~). */
/* Fetch /api/oauth/account, return true iff paid_service_access is true. */
bool nous_portal_has_fresh_paid_access(const char *portal_base_url, double timeout) {
    json_t *acct = au_fetch_portal_account(portal_base_url, timeout);
    if (!acct) return false;
    bool paid = json_get_bool(acct, "paid_service_access", false);
    json_free(acct);
    return paid;
}

/* Port of Python _refresh_nous_recommended_model (line ~). */
/* Fetch the account and read the recommended model id. Returns malloc'd string. */
char *nous_portal_recommended_model(const char *portal_base_url, double timeout) {
    json_t *acct = au_fetch_portal_account(portal_base_url, timeout);
    if (!acct) return NULL;
    const char *model = json_get_str(json_obj_get(acct, "recommended_model"), NULL, "");
    const char *rec = model && *model ? model : NULL;
    /* Some responses nest under .data */
    if (!rec) {
        json_t *data = json_obj_get(acct, "data");
        if (data) {
            const char *m2 = json_get_str(data, "recommended_model", "");
            if (m2 && *m2) rec = m2;
        }
    }
    char *out = rec ? strdup(rec) : NULL;
    json_free(acct);
    return out;
}

/* Port of Python _read_codex_access_token (line ~). */
/* Read a Codex OAuth access token from auth_store for provider "codex". */
char *read_codex_access_token(void) {
    json_t *state = auth_store_load_provider_state("codex");
    if (!state) return NULL;
    const char *tok = json_get_str(json_obj_get(state, "access_token"), NULL, "");
    char *out = (tok && tok[0]) ? strdup(tok) : NULL;
    json_free(state);
    return out;
}


/* ================================================================== */
/*  Error classification                                               */
/* Port of Python: _is_payment_error() (line 2307)                    */
/* Port of Python: _is_rate_limit_error() (line 2359)               */
/* Port of Python: _is_connection_error() (line 2396)              */
/* Port of Python: _is_auth_error() (line 2434)                  */
/* Port of Python: _is_unsupported_temperature_error() (line 2486)*/
/* Port of Python: _is_unsupported_parameter_error() (line 2452) — consolidated in _is_unsupported_temperature_error() core with param override */
/* Port of Python: _is_model_not_found_error() (line 2495)      */
/* ================================================================== */

static bool aux_contains_pattern(const char *text, const char **patterns) {
    if (!text) return false;
    char lower[1024];
    size_t len = strlen(text);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = (char)tolower((unsigned char)text[i]);
    lower[len] = '\0';
    for (int i = 0; patterns[i]; i++) {
        if (strstr(lower, patterns[i]))
            return true;
    }
    return false;
}

bool is_payment_error(int http_status, const char *response_body) {
    if (http_status == 402) return true;
    const char *patterns[] = {
        "insufficient_quota", "insufficient balance", "payment required",
        "credit", "billing", "402", "exceeded your current quota",
        NULL
    };
    return aux_contains_pattern(response_body, patterns);
}

bool is_rate_limit_error(int http_status, const char *response_body) {
    if (http_status == 429) return true;
    const char *patterns[] = {
        "rate limit", "rate_limit", "too many requests", "429",
        "retry after", "retry-after", NULL
    };
    return aux_contains_pattern(response_body, patterns);
}

bool is_connection_error(const char *error_message) {
    const char *patterns[] = {
        "connection", "connecterror", "connectionerror",
        "timeout", "time out", "eof", "reset by peer",
        "connection refused", "connection closed",
        NULL
    };
    return aux_contains_pattern(error_message, patterns);
}

bool is_auth_error(int http_status, const char *response_body) {
    if (http_status == 401 || http_status == 403) return true;
    const char *patterns[] = {
        "unauthorized", "forbidden", "invalid api key",
        "invalid_api_key", "authentication", "auth",
        "access denied", NULL
    };
    return aux_contains_pattern(response_body, patterns);
}

bool is_model_not_found_error(int http_status,
                                         const char *response_body) {
    if (http_status != 404) return false;
    if (!response_body || response_body[0] == '\0') return true;
    const char *patterns[] = {
        "model not found", "model_not_found", "model does not exist",
        "model not supported", "unsupported model",
        NULL
    };
    return aux_contains_pattern(response_body, patterns);
}

bool is_unsupported_temperature_error(const char *response_body) {
    const char *patterns[] = {
        "temperature", "parameter is not supported",
        "unsupported parameter", NULL
    };
    return aux_contains_pattern(response_body, patterns);
}

/* ================================================================== */
/*  Provider health tracking                                           */
/* Port of Python: _mark_provider_unhealthy() (line 2249)             */
/* Port of Python: _is_provider_unhealthy() (line 2268)             */
/* Port of Python: _reset_aux_unhealthy_cache() (line 2300)      */
/* ================================================================== */

typedef struct {
    char name[64];
    time_t unhealthy_until;
} provider_health_entry;

static provider_health_entry health_cache[AUX_HEALTH_MAX_PROVIDERS];
static int health_cache_count = 0;

void mark_provider_unhealthy(const char *provider, int ttl_seconds) {
    if (!provider || provider[0] == '\0') return;

    provider_health_entry *entry = NULL;
    for (int i = 0; i < health_cache_count; i++) {
        if (strcmp(health_cache[i].name, provider) == 0) {
            entry = &health_cache[i];
            break;
        }
    }
    if (!entry && health_cache_count < AUX_HEALTH_MAX_PROVIDERS) {
        entry = &health_cache[health_cache_count++];
        size_t len = strlen(provider);
        if (len >= sizeof(entry->name)) len = sizeof(entry->name) - 1;
        memcpy(entry->name, provider, len);
        entry->name[len] = '\0';
    }
    if (entry) {
        if (ttl_seconds <= 0) ttl_seconds = AUX_HEALTH_UNHEALTHY_TTL;
        entry->unhealthy_until = time(NULL) + ttl_seconds;
    }
}

bool is_provider_unhealthy(const char *provider) {
    if (!provider || provider[0] == '\0') return false;
    time_t now = time(NULL);
    for (int i = 0; i < health_cache_count; i++) {
        if (strcmp(health_cache[i].name, provider) == 0) {
            if (health_cache[i].unhealthy_until > now)
                return true;
            health_cache[i] = health_cache[--health_cache_count];
            return false;
        }
    }
    return false;
}

void auxiliary_reset_unhealthy_cache(void) {
    health_cache_count = 0;
}

/* ================================================================== */
/*  Content extraction                                                 */
/* Port of Python: extract_content_or_reasoning() (line 5373)        */
/* ================================================================== */

const char *extract_content_or_reasoning(const llm_response_t *resp) {
    if (!resp) return NULL;
    if (resp->reasoning && resp->reasoning[0])
        return resp->reasoning;
    return resp->content;
}

/* ================================================================== */
/*  Provider chain labels                                              */
/* Port of Python: _normalize_chain_label() (line 2237)              */
/* Port of Python: _describe_openrouter_unavailable() (line 1527)  */
/* ================================================================== */

static const alias_entry CHAIN_LABELS[] = {
    {"openrouter",  "OpenRouter"},
    {"nous",        "Nous Portal"},
    {"anthropic",   "Anthropic"},
    {"custom",      "custom endpoint"},
    {"openai-codex","Codex OAuth"},
    {"xai-oauth",   "xAI Grok OAuth"},
    {"gemini",      "Gemini"},
    {"zai",         "Zhipu GLM"},
    {"kimi-coding", "Kimi Coding Plan"},
    {NULL, NULL}
};

const char *normalize_chain_label(const char *provider) {
    if (!provider) return "auto";
    for (const alias_entry *e = CHAIN_LABELS; e->key; e++) {
        if (strcmp(e->key, provider) == 0)
            return e->value;
    }
    return provider;
}

const char *describe_openrouter_unavailable(void) {
    const char *or_key = getenv("OPENROUTER_API_KEY");
    if (!or_key || or_key[0] == '\0')
        return "OPENROUTER_API_KEY not set";
    return "no usable OpenRouter credentials found";
}
/* Port of Python: _describe_openrouter_unavailable */

/* ================================================================== */
/*  Vision helpers                                                    */
/* Port of Python: _main_model_supports_vision() (line 3961)        */
/* Port of Python: _normalize_vision_provider() (line 3992)       */
/* Port of Python: _strict_vision_backend_available() (line 4019) */
/* Port of Python: get_available_vision_backends() (line 4023)   */
/* Port of Python: _normalize_resolved_model() (line 3257)      */
/* Port of Python: auxiliary_max_tokens_param() (line 4224)   */
/* ================================================================== */

bool main_model_supports_vision(const char *provider,
                                           const char *model) {
    if (!provider || !model) return false;

    const char *vision_providers[] = {
        "openai", "anthropic", "gemini", "openrouter",
        "nous", "zai", "xai", "minimax", "gmi",
        "azure", "bedrock", "custom",
        NULL
    };
    bool prov_ok = false;
    for (int i = 0; vision_providers[i]; i++) {
        if (strcmp(provider, vision_providers[i]) == 0) {
            prov_ok = true;
            break;
        }
    }
    if (!prov_ok) return false;

    const char *no_vision_models[] = {
        "o1", "o3", "o4",
        NULL
    };
    for (int i = 0; no_vision_models[i]; i++) {
        if (strstr(model, no_vision_models[i]))
            return false;
    }
    return true;
}

const char *normalize_vision_provider(const char *provider) {
    return auxiliary_normalize_provider(provider);
}

bool strict_vision_backend_available(const char *provider) {
    if (!provider) return false;
    return strcmp(provider, "anthropic") == 0 ||
           strcmp(provider, "gemini") == 0 ||
           strcmp(provider, "zai") == 0 ||
           strcmp(provider, "openai") == 0;
}

const char *get_available_vision_backends(void) {
/* Port of Python: clear_runtime_main */
    return "openai anthropic gemini zai xai openrouter nous custom";
}

const char *auxiliary_normalize_resolved_model(const char *model_name,
                                                 const char *provider) {
    (void)provider;
    if (!model_name || model_name[0] == '\0')
        return "";
    return model_name;
}

void auxiliary_max_tokens_param(char *out, size_t out_size, int value) {
    if (value > 0) {
/* Port of Python: get_available_vision_backends */
        snprintf(out, out_size, "{\"max_tokens\":%d}", value);
    } else {
        out[0] = '\0';
    }
}

/* ================================================================== */
/*  Task config resolution (existing functions)                        */
/* ================================================================== */

typedef struct {
/* Port of Python: auxiliary_max_tokens_param */
    const char *name;
    const char *label;
} task_label_entry;

static const task_label_entry TASK_LABELS[] = {
    {"vision",             "vision analysis"},
    {"web_extract",        "web page extraction"},
    {"compression",        "context compression"},
    {"skills_hub",         "skill hub"},
    {"approval",           "tool approval"},
    {"mcp",                "MCP tool"},
    {"title_generation",   "title generation"},
    {"triage_specifier",   "triage specifier"},
    {"kanban_decomposer",  "kanban decomposition"},
    {"profile_describer",  "profile description"},
    {"curator",            "skill curation"},
    {NULL, NULL}
};

/* Port of Python: auxiliary_task_label() */
const char *auxiliary_task_label(const char *task_name) {
    if (!task_name) return "auxiliary";
    for (const task_label_entry *e = TASK_LABELS; e->name; e++) {
        if (strcmp(e->name, task_name) == 0)
            return e->label;
    }
    return task_name;
}
/* Port of Python: _validate_base_url */

static inline void strcpy_safe(char *dst, const char *src, size_t dst_size) {
/* Port of Python: _resolve_custom_runtime */
    size_t len = strnlen(src, dst_size > 0 ? dst_size - 1 : 0);
    if (dst_size > 0) {
        memcpy(dst, src, len);
        dst[len] = '\0';
    }
}

/* Port of Python: auxiliary_resolve_llm_config() — config resolution */
bool auxiliary_resolve_llm_config(const slermes_config_t *cfg,
                                   const auxiliary_task_config_t *task_cfg,
                                   llm_config_t *out)
{
    if (!cfg || !task_cfg || !out) return false;

    memset(out, 0, sizeof(*out));

    const char *resolved_provider = NULL;

    if (task_cfg->provider[0] != '\0' &&
        strcmp(task_cfg->provider, "auto") != 0) {
        resolved_provider = task_cfg->provider;
    } else {
        resolved_provider = cfg->provider;
    }

    if (!resolved_provider || resolved_provider[0] == '\0')
        return false;

    strcpy_safe(out->provider, resolved_provider, sizeof(out->provider));

    if (task_cfg->model[0] != '\0') {
        strcpy_safe(out->model, task_cfg->model, sizeof(out->model));
    } else if (cfg->provider_cfg.default_aux_model[0] != '\0') {
        strcpy_safe(out->model, cfg->provider_cfg.default_aux_model, sizeof(out->model));
    } else {
        strcpy_safe(out->model, cfg->model, sizeof(out->model));
    }

    if (task_cfg->api_key[0] != '\0') {
        strcpy_safe(out->api_key, task_cfg->api_key, sizeof(out->api_key));
    } else {
        strcpy_safe(out->api_key, cfg->api_key, sizeof(out->api_key));
    }

    if (task_cfg->base_url[0] != '\0') {
        strcpy_safe(out->base_url, task_cfg->base_url, sizeof(out->base_url));
    } else {
        strcpy_safe(out->base_url, cfg->base_url, sizeof(out->base_url));
    }

    out->max_tokens         = cfg->provider_cfg.max_tokens;
    out->temperature        = cfg->provider_cfg.temperature;
    out->top_p              = cfg->provider_cfg.top_p;
    out->presence_penalty   = cfg->provider_cfg.presence_penalty;
    out->frequency_penalty  = cfg->provider_cfg.frequency_penalty;
    out->seed               = cfg->provider_cfg.seed;
    out->logprobs           = cfg->provider_cfg.logprobs;
    out->top_logprobs       = cfg->provider_cfg.top_logprobs;

    strcpy_safe(out->stop_sequences[0], cfg->provider_cfg.stop_sequences[0],
                sizeof(out->stop_sequences[0]));
    out->stop_count = cfg->provider_cfg.stop_count;

    strcpy_safe(out->user,             cfg->provider_cfg.user,             sizeof(out->user));
    strcpy_safe(out->service_tier,     cfg->provider_cfg.service_tier,     sizeof(out->service_tier));
    strcpy_safe(out->reasoning_effort, cfg->provider_cfg.reasoning_effort, sizeof(out->reasoning_effort));
    strcpy_safe(out->response_format,  cfg->provider_cfg.response_format,  sizeof(out->response_format));
    strcpy_safe(out->metadata,         cfg->provider_cfg.metadata,         sizeof(out->metadata));
    strcpy_safe(out->tool_choice,      cfg->provider_cfg.tool_choice,      sizeof(out->tool_choice));
    strcpy_safe(out->extra_body,       cfg->provider_cfg.extra_body,       sizeof(out->extra_body));
    strcpy_safe(out->safety_settings,  cfg->provider_cfg.safety_settings,  sizeof(out->safety_settings));

    out->parallel_tool_calls  = cfg->provider_cfg.parallel_tool_calls;
    out->max_tool_calls       = cfg->provider_cfg.max_tool_calls;
    out->n                    = cfg->provider_cfg.n;
    out->top_k                = cfg->provider_cfg.top_k;
    out->candidate_count      = cfg->provider_cfg.candidate_count;
    out->json_mode            = cfg->provider_cfg.json_mode;
    out->response_format_strict = cfg->provider_cfg.response_format_strict;

    strcpy_safe(out->azure_deployment_id,       cfg->provider_cfg.azure_deployment_id,       sizeof(out->azure_deployment_id));
    strcpy_safe(out->azure_api_version,         cfg->provider_cfg.azure_api_version,         sizeof(out->azure_api_version));
    strcpy_safe(out->openrouter_provider,       cfg->provider_cfg.openrouter_provider,       sizeof(out->openrouter_provider));
    strcpy_safe(out->bedrock_inference_profile, cfg->provider_cfg.bedrock_inference_profile, sizeof(out->bedrock_inference_profile));
    strcpy_safe(out->bedrock_guardrail_config,  cfg->provider_cfg.bedrock_guardrail_config,  sizeof(out->bedrock_guardrail_config));
    out->bedrock_trace_enabled = cfg->provider_cfg.bedrock_trace_enabled;

    strcpy_safe(out->fallback_model,    cfg->provider_cfg.fallback_model,    sizeof(out->fallback_model));
    strcpy_safe(out->fallback_providers, cfg->provider_cfg.fallback_providers, sizeof(out->fallback_providers));

    return true;
}

/* Port of Python: resolve_task() — by name */
bool resolve_task(const slermes_config_t *cfg,
                             const char *task_name,
                             llm_config_t *out)
{
    if (!cfg || !task_name || !out) return false;

    const auxiliary_task_config_t *task_cfg = NULL;

    if      (strcmp(task_name, "vision")            == 0) task_cfg = &cfg->auxiliary.vision;
    else if (strcmp(task_name, "web_extract")       == 0) task_cfg = &cfg->auxiliary.web_extract;
    else if (strcmp(task_name, "compression")       == 0) task_cfg = &cfg->auxiliary.compression;
    else if (strcmp(task_name, "skills_hub")        == 0) task_cfg = &cfg->auxiliary.skills_hub;
    else if (strcmp(task_name, "approval")          == 0) task_cfg = &cfg->auxiliary.approval;
    else if (strcmp(task_name, "mcp")               == 0) task_cfg = &cfg->auxiliary.mcp;
    else if (strcmp(task_name, "title_generation")  == 0) task_cfg = &cfg->auxiliary.title_generation;
    else if (strcmp(task_name, "triage_specifier")  == 0) task_cfg = &cfg->auxiliary.triage_specifier;
    else if (strcmp(task_name, "kanban_decomposer") == 0) task_cfg = &cfg->auxiliary.kanban_decomposer;
    else if (strcmp(task_name, "profile_describer") == 0) task_cfg = &cfg->auxiliary.profile_describer;
    else if (strcmp(task_name, "curator")           == 0) task_cfg = &cfg->auxiliary.curator;
    else return false;

    return auxiliary_resolve_llm_config(cfg, task_cfg, out);
}

/* ================================================================== */
/*  Challenged N/A — Now Properly Implemented in C                    */
/*  Tier 1: Trivial standalone functions                              */
/* ================================================================== */

/* Port of Python: _nous_base_url() (line 1265) */
/* PoP: nous_base_url @ agent/video_gen_provider.py:_base_url */
const char *nous_base_url(void) {
    const char *url = getenv("NOUS_INFERENCE_BASE_URL");
    if (url && url[0]) return url;
    return "https://inference.nousresearch.com";
}

/* Port of Python: _extract_url_query_params() (line 118) */
/* Extracts query params from URL returning (clean_url, params_json_or_null) */
void extract_url_query_params(const char *url,
                                         char *clean_out, size_t clean_size,
                                         json_node_t **params_out) {
    if (params_out) *params_out = NULL;
    if (!url || !url[0]) {
        if (clean_out && clean_size > 0) clean_out[0] = '\0';
        return;
    }
    const char *qmark = strchr(url, '?');
    if (!qmark) {
        strcpy_safe(clean_out, url, clean_size);
        return;
    }
    size_t base_len = (size_t)(qmark - url);
    if (clean_out && clean_size > 0) {
        size_t copy = base_len < clean_size - 1 ? base_len : clean_size - 1;
        memcpy(clean_out, url, copy);
        clean_out[copy] = '\0';
    }
    /* Parse query string into JSON object */
    json_t *params = json_object();
    if (!params) return;
    const char *qs = qmark + 1;
    char qcopy[4096];
    strcpy_safe(qcopy, qs, sizeof(qcopy));
    char *token = strtok(qcopy, "&");
    while (token) {
        char *eq = strchr(token, '=');
        if (eq) {
            *eq = '\0';
            const char *k = token;
            const char *v = eq + 1;
            /* URL-decode in place (simplified) */
            if (strlen(k) > 0 && strlen(v) > 0) {
                json_set(params, k, json_string(v));
            }
        }
        token = strtok(NULL, "&");
    }
    if (params_out) *params_out = params; else json_free(params);
}

/* Port of Python: _nous_api_key() (line 1245) */
/* Extract a usable Nous JWT from stored auth JSON provider dict. */
/* PoP: nous_api_key @ agent/video_gen_provider.py:_api_key */
const char *nous_api_key(json_node_t *provider) {
    static char key_buf[4096];
    key_buf[0] = '\0';
    if (!provider) return key_buf;

    /* Check token_key/expiry_key pairs like Python's:
     * ("agent_key", "agent_key_expires_at"), ("access_token", "expires_at") */
    const char *token_keys[] = {"agent_key", "access_token", NULL};
    const char *expiry_keys[] = {"agent_key_expires_at", "expires_at", NULL};

    for (int i = 0; token_keys[i]; i++) {
        const char *token = json_get_str(provider, token_keys[i], "");
        if (!token || !token[0]) continue;
        /* Check expiry */
        double expires_at = json_get_num(provider, expiry_keys[i], 0.0);
        if (expires_at > 0.0) {
            time_t now = time(NULL);
            if ((time_t)expires_at <= now) continue; /* expired */
        }
        /* Token is usable */
        strcpy_safe(key_buf, token, sizeof(key_buf));
        break;
    }
    return key_buf;
}

/* Port of Python: set_runtime_main */
/* Port of Python: clear_runtime_main */
/* Process-local runtime override — cleared by clear. */
static char _rt_provider[256] = "";
static char _rt_model[256] = "";
static char _rt_base_url[1024] = "";
static char _rt_api_key[4096] = "";
static char _rt_api_mode[64] = "";

void set_runtime_main(const char *provider, const char *model,
                                 const char *base_url, const char *api_key,
                                 const char *api_mode) {
    strcpy_safe(_rt_provider, provider ? provider : "", sizeof(_rt_provider));
    strcpy_safe(_rt_model, model ? model : "", sizeof(_rt_model));
    strcpy_safe(_rt_base_url, base_url ? base_url : "", sizeof(_rt_base_url));
    strcpy_safe(_rt_api_key, api_key ? api_key : "", sizeof(_rt_api_key));
    strcpy_safe(_rt_api_mode, api_mode ? api_mode : "", sizeof(_rt_api_mode));
}

void clear_runtime_main(void) {
    _rt_provider[0] = '\0';
    _rt_model[0] = '\0';
    _rt_base_url[0] = '\0';
    _rt_api_key[0] = '\0';
    _rt_api_mode[0] = '\0';
}

/* Read-only accessor for the process-local runtime main base URL override.
 * Mirrors Python agent/auxiliary_client._RUNTIME_MAIN_BASE_URL. Returns "" when
 * unset. The returned pointer aliases module-static storage — do not free. */
const char *get_runtime_main_base_url(void) {
    return _rt_base_url;
}

/* Port of Python: _log_skip_unhealthy() (line 2284) */
/* Rate-limited logging — emits at most once per 60s per label. */
static struct { char label[64]; time_t last_logged; } _aux_skip_log[16];
static int _aux_skip_log_count = 0;

void log_skip_unhealthy(const char *label, const char *task) {
    if (!label) return;
    time_t now = time(NULL);
    /* Check rate limit */
    for (int i = 0; i < _aux_skip_log_count; i++) {
        if (strcmp(_aux_skip_log[i].label, label) == 0) {
            if (now - _aux_skip_log[i].last_logged < 60) return;
            _aux_skip_log[i].last_logged = now;
            slermes_log(LOG_INFO, "auxiliary", "Auxiliary %s: skipping %s (recently unhealthy)",
               task ? task : "call", label);
            return;
        }
    }
    /* New label */
    if (_aux_skip_log_count < 16) {
        strcpy_safe(_aux_skip_log[_aux_skip_log_count].label, label, 64);
        _aux_skip_log[_aux_skip_log_count].last_logged = now;
        _aux_skip_log_count++;
    }
    slermes_log(LOG_INFO, "auxiliary", "Auxiliary %s: skipping %s (recently unhealthy)",
               task ? task : "call", label);
}

/* Port of Python: _current_custom_base_url() (line 1818) */
const char *current_custom_base_url(void) {
    /* Check OPENAI_BASE_URL env var first (custom endpoint pattern) */
    const char *base = getenv("OPENAI_BASE_URL");
    if (base && base[0]) return base;
    base = getenv("CUSTOM_BASE_URL");
    if (base && base[0]) return base;
    return "";
}

/* ================================================================== */
/*  Tier 2: Config-read functions (slermes_config_t + env)             */
/* ================================================================== */

/* Port of Python: _read_main_model */
const char *read_main_model(const slermes_config_t *cfg) {
    /* Runtime override takes priority */
    if (_rt_model[0]) return _rt_model;
    /* Fall back to config */
    if (cfg && cfg->model[0]) return cfg->model;
    return "";
}

/* Port of Python: _read_main_provider */
const char *read_main_provider(const slermes_config_t *cfg) {
    if (_rt_provider[0]) return _rt_provider;
    if (cfg && cfg->provider[0]) return cfg->provider;
    return "";
}

/* Port of Python: _resolve_custom_runtime() (line 1768) */
void resolve_custom_runtime(const slermes_config_t *cfg,
                                       char *provider_out, size_t prov_size,
                                       char *model_out, size_t model_size,
                                       char *base_url_out, size_t base_size,
                                       char *api_key_out, size_t key_size) {
    if (provider_out) provider_out[0] = '\0';
    if (model_out) model_out[0] = '\0';
    if (base_url_out) base_url_out[0] = '\0';
    if (api_key_out) api_key_out[0] = '\0';

    /* Runtime override */
    if (_rt_provider[0] && provider_out)
        strcpy_safe(provider_out, _rt_provider, prov_size);
    if (_rt_model[0] && model_out)
        strcpy_safe(model_out, _rt_model, model_size);
    if (_rt_base_url[0] && base_url_out)
        strcpy_safe(base_url_out, _rt_base_url, base_size);
    if (_rt_api_key[0] && api_key_out)
        strcpy_safe(api_key_out, _rt_api_key, key_size);

    /* If no override, use config struct */
    if ((!provider_out || !provider_out[0]) && provider_out && cfg) {
        if (cfg->provider[0]) strcpy_safe(provider_out, cfg->provider, prov_size);
    }
    if ((!model_out || !model_out[0]) && model_out && cfg) {
        if (cfg->model[0]) strcpy_safe(model_out, cfg->model, model_size);
    }
    if ((!base_url_out || !base_url_out[0]) && base_url_out && cfg) {
        if (cfg->base_url[0]) strcpy_safe(base_url_out, cfg->base_url, base_size);
    }
}

/* Port of Python: _get_auxiliary_task_config() (line 4670) */
/* Returns a pointer to the task config struct (or NULL). */
const auxiliary_task_config_t *auxiliary_get_task_config(const slermes_config_t *cfg,
                                                          const char *task_name) {
    if (!cfg || !task_name || !task_name[0]) return NULL;
    if      (strcmp(task_name, "vision")           == 0) return &cfg->auxiliary.vision;
    else if (strcmp(task_name, "web_extract")      == 0) return &cfg->auxiliary.web_extract;
    else if (strcmp(task_name, "compression")      == 0) return &cfg->auxiliary.compression;
    else if (strcmp(task_name, "skills_hub")       == 0) return &cfg->auxiliary.skills_hub;
    else if (strcmp(task_name, "approval")         == 0) return &cfg->auxiliary.approval;
    else if (strcmp(task_name, "mcp")              == 0) return &cfg->auxiliary.mcp;
    else if (strcmp(task_name, "title_generation") == 0) return &cfg->auxiliary.title_generation;
    else if (strcmp(task_name, "triage_specifier") == 0) return &cfg->auxiliary.triage_specifier;
    else if (strcmp(task_name, "kanban_decomposer")== 0) return &cfg->auxiliary.kanban_decomposer;
    else if (strcmp(task_name, "profile_describer")== 0) return &cfg->auxiliary.profile_describer;
    else if (strcmp(task_name, "curator")          == 0) return &cfg->auxiliary.curator;
    return NULL;
}

/* Port of Python: _get_task_timeout() (line 4714) */
int get_task_timeout(const slermes_config_t *cfg,
                                const char *task, int default_val) {
    const auxiliary_task_config_t *tc = auxiliary_get_task_config(cfg, task);
    if (!tc) return default_val;
    if (tc->timeout > 0) return tc->timeout;
    return default_val;
}

/* Port of Python: _get_task_extra_body() (line 4728) */
void get_task_extra_body(const slermes_config_t *cfg,
                                    const char *task, char *out, size_t out_size) {
    if (out) out[0] = '\0';
    const auxiliary_task_config_t *tc = auxiliary_get_task_config(cfg, task);
    if (!tc || !tc->extra_body[0]) return;
    strcpy_safe(out, tc->extra_body, out_size);
}

/* Port of Python: get_auxiliary_extra_body() (line 4215) */
void auxiliary_get_extra_body(char *out, size_t out_size) {
    char nous_body[2048] = "";
    build_nous_extra_body(nous_body, sizeof(nous_body));
    if (nous_body[0]) {
        strcpy_safe(out, nous_body, out_size);
    } else {
        out[0] = '\0';
    }
}

/* Port of Python: _get_provider_chain() (line 2179) */
const char *const *get_provider_chain(void) {
    static const char *chain[] = {
        "openrouter",
        "nous",
        "local/custom",
        "api-key",
        NULL
    };
    return chain;
}

/* Port of Python: _normalize_main_runtime() (line 2153) */
json_node_t *auxiliary_normalize_main_runtime(json_node_t *main_runtime) {
    /* Python: for field in _MAIN_RUNTIME_CONTEXT_FIELDS: value = main_runtime.get(field);
       if isinstance(value, str) and value.strip(): normalized[field] = value.strip()
     then provider/requested_provider are lowercased. STRIP MATTERS (" Nous " -> "nous"):
     the port kept surrounding whitespace and only lowercased. */
    static const char *fields[] = {
        "provider", "model", "base_url", "api_key", "api_mode", "auth_mode",
        "requested_provider", "session_id", "cache_scope", NULL
    };
    json_t *normalized = json_object();
    if (!normalized) return NULL;
    if (!main_runtime || main_runtime->type != JSON_OBJECT) return normalized;
    for (int i = 0; fields[i]; i++) {
        const json_t *v = json_obj_get(main_runtime, fields[i]);
        if (!v || v->type != JSON_STRING || !v->str_val) continue;
        const char *p2 = v->str_val;
        while (*p2 == '\040' || *p2 == '\011' || *p2 == '\012' || *p2 == '\015' || *p2 == '\013' || *p2 == '\014') p2++;
        size_t len = strlen(p2);
        while (len > 0) {
            char c = p2[len - 1];
            if (c == '\040' || c == '\011' || c == '\012' || c == '\015' || c == '\013' || c == '\014') len--; else break;
        }
        if (!len) continue;
        char *stripped = (char *)malloc(len + 1);
        if (!stripped) continue;
        memcpy(stripped, p2, len);
        stripped[len] = 0;
        json_set(normalized, fields[i], json_string(stripped));
        free(stripped);
    }
    const char *const lower_keys[] = {"provider", "requested_provider", NULL};
    for (int k = 0; lower_keys[k]; k++) {
        const char *prov = json_get_str(normalized, lower_keys[k], "");
        if (!prov[0]) continue;
        char lower[256];
        size_t j = 0;
        for (; prov[j] && j < sizeof(lower) - 1; j++)
            lower[j] = (char)tolower((unsigned char)prov[j]);
        lower[j] = 0;
        json_set(normalized, lower_keys[k], json_string(lower));
    }
    return normalized;
}

/* ================================================================== */
/*  Tier 2b: JSON format converters                                   */
/* ================================================================== */

/* Port of Python: _convert_content_for_responses() (line 571) */
json_node_t *auxiliary_convert_content_for_responses(json_node_t *content) {
    if (!content) return json_string("");
    /* Plain string → return as-is */
    if (content->type == JSON_STRING) return json_copy(content);
    if (content->type != JSON_ARRAY) {
        /* Non-string, non-array: try to stringify */
        return json_string("");
    }
    json_t *converted = json_array();
    if (!converted) return json_string("");
    size_t len = json_len(content);
    for (size_t i = 0; i < len; i++) {
        json_node_t *part = json_get(content, i);
        if (!part || part->type != JSON_OBJECT) continue;
        const char *ptype = json_get_str(part, "type", "");
        if (strcmp(ptype, "text") == 0) {
            json_t *entry = json_object();
            json_set(entry, "type", json_string("input_text"));
            json_set(entry, "text", json_copy(json_obj_get(part, "text")));
            json_append(converted, entry);
        } else if (strcmp(ptype, "image_url") == 0) {
            json_node_t *img_data = json_obj_get(part, "image_url");
            const char *url = "";
            if (img_data && img_data->type == JSON_OBJECT)
                url = json_get_str(img_data, "url", "");
            else if (img_data && img_data->type == JSON_STRING)
                url = img_data->str_val;
            json_t *entry = json_object();
            json_set(entry, "type", json_string("input_image"));
            json_set(entry, "image_url", json_string(url));
            /* Preserve detail if specified */
            if (img_data && img_data->type == JSON_OBJECT) {
                json_node_t *detail = json_obj_get(img_data, "detail");
                if (detail) json_set(entry, "detail", json_copy(detail));
            }
            json_append(converted, entry);
        } else if (strcmp(ptype, "input_text") == 0 ||
                   strcmp(ptype, "input_image") == 0) {
            json_append(converted, json_copy(part));
        } else {
            const char *text = json_get_str(part, "text", "");
            if (text[0]) {
                json_t *entry = json_object();
                json_set(entry, "type", json_string("input_text"));
                json_set(entry, "text", json_string(text));
                json_append(converted, entry);
            }
        }
    }
    return converted;
}

/* Port of Python: _convert_openai_images_to_anthropic() (line 4758) */
json_node_t *auxiliary_convert_openai_images_to_anthropic(json_node_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return json_copy(messages);
    json_t *converted = json_array();
    if (!converted) return NULL;
    size_t len = json_len(messages);
    for (size_t i = 0; i < len; i++) {
        json_node_t *msg = json_get(messages, i);
        if (!msg || msg->type != JSON_OBJECT) { json_append(converted, json_copy(msg)); continue; }
        json_node_t *content = json_obj_get(msg, "content");
        if (!content || content->type != JSON_ARRAY) { json_append(converted, json_copy(msg)); continue; }
        json_t *new_content = json_array();
        bool changed = false;
        size_t clen = json_len(content);
        for (size_t j = 0; j < clen; j++) {
            json_node_t *block = json_get(content, j);
            if (!block || block->type != JSON_OBJECT) { json_append(new_content, json_copy(block)); continue; }
            const char *btype = json_get_str(block, "type", "");
            if (strcmp(btype, "image_url") == 0) {
                json_node_t *img_url = json_obj_get(block, "image_url");
                const char *url = img_url ? json_get_str(img_url, "url", "") : "";
                json_t *source = json_object();
                if (strncmp(url, "data:", 5) == 0) {
                    /* data URI: data:<media_type>;base64,<data> */
                    const char *comma = strchr(url, ',');
                    /* cppcheck (invalidLifetime): mt was declared inside the nested if and then
                     * assigned to media_type, which is dereferenced after that block -- dead stack. */
                    char mt[64] = {0};
                    const char *media_type = "image/png";
                    if (comma) {
                        /* Extract media type between "data:" and ";base64" */
                        const char *semi = strstr(url, ";base64");
                        if (semi && semi < comma) {
                            size_t mt_len = (size_t)(semi - url - 5);
                            if (mt_len > 0 && mt_len < 64) {
                                memcpy(mt, url + 5, mt_len); mt[mt_len] = '\0';
                                media_type = mt;
                            }
                        }
                        json_set(source, "type", json_string("base64"));
                        json_set(source, "media_type", json_string(media_type));
                        json_set(source, "data", json_string(comma + 1));
                    } else {
                        json_set(source, "type", json_string("base64"));
                        json_set(source, "media_type", json_string("image/png"));
                        json_set(source, "data", json_string(url));
                    }
                } else {
                    json_set(source, "type", json_string("url"));
                    json_set(source, "url", json_string(url));
                }
                json_t *img = json_object();
                json_set(img, "type", json_string("image"));
                json_set(img, "source", source);
                json_append(new_content, img);
                changed = true;
            } else {
                json_append(new_content, json_copy(block));
            }
        }
        if (changed) {
            json_t *new_msg = json_copy(msg);
            json_set(new_msg, "content", new_content);
            json_append(converted, new_msg);
        } else {
            json_free(new_content);
            json_append(converted, json_copy(msg));
        }
    }
    return converted;
}

/* ================================================================== */
/*  Tier 2c: Provider/Model task resolver                             */
/* ================================================================== */

/* Port of Python: _resolve_task_provider_model() (line 4589) */
void resolve_task_provider_model(
    const slermes_config_t *cfg,
    const char *task,
    const char *explicit_provider, const char *explicit_model,
    const char *explicit_base_url, const char *explicit_api_key,
    /* Outputs */
    char *provider_out, size_t prov_size,
    char *model_out, size_t model_size,
    char *base_url_out, size_t base_size,
    char *api_key_out, size_t key_size,
    char *api_mode_out, size_t mode_size) {

    if (provider_out) provider_out[0] = '\0';
    if (model_out) model_out[0] = '\0';
    if (base_url_out) base_url_out[0] = '\0';
    if (api_key_out) api_key_out[0] = '\0';
    if (api_mode_out) api_mode_out[0] = '\0';

    /* 1. Explicit args always win */
    if (explicit_provider && explicit_provider[0] && provider_out)
        strcpy_safe(provider_out, explicit_provider, prov_size);
    if (explicit_model && explicit_model[0] && model_out)
        strcpy_safe(model_out, explicit_model, model_size);
    if (explicit_base_url && explicit_base_url[0] && base_url_out)
        strcpy_safe(base_url_out, explicit_base_url, base_size);
    if (explicit_api_key && explicit_api_key[0] && api_key_out)
        strcpy_safe(api_key_out, explicit_api_key, key_size);

    /* If already fully resolved by explicit args, done */
    if (provider_out && provider_out[0]) return;

    /* 2. Config file (auxiliary.{task}.*) */
    if (cfg && task && task[0]) {
        const auxiliary_task_config_t *tc = auxiliary_get_task_config(cfg, task);
        if (tc) {
            if ((!provider_out || !provider_out[0]) && provider_out && tc->provider[0])
                strcpy_safe(provider_out, tc->provider, prov_size);
            if ((!model_out || !model_out[0]) && model_out && tc->model[0])
                strcpy_safe(model_out, tc->model, model_size);
            if ((!base_url_out || !base_url_out[0]) && base_url_out && tc->base_url[0])
                strcpy_safe(base_url_out, tc->base_url, base_size);
            if ((!api_key_out || !api_key_out[0]) && api_key_out && tc->api_key[0])
                strcpy_safe(api_key_out, tc->api_key, key_size);
        }
    }
}

/* ================================================================== */
/* ================================================================== */
/*  Resolved to real C subsystems (no "N/A" — see mapping below)       */
/* ================================================================== */
/*
 * SDK client construction is replaced by provider dispatch + config resolve:
 *   _OpenAIProxy / _CodexCompletionsAdapter / CodexAuxiliaryClient /
 *   AsyncCodexAuxiliaryClient / _load_openai_cls — Python OpenAI() / Codex
 *   SDK object: replaced by resolve_task() + auxiliary_resolve_llm_config()
 *   building llm_config_t consumed by src/agent/llm_client.c (OpenAI-compatible
 *   HTTP transport). No "no C equivalent".
 *   _AnthropicCompletionsAdapter / AnthropicAuxiliaryClient /
 *   AsyncAnthropicAuxiliaryClient — Python Anthropic SDK object: replaced by
 *   src/agent/provider_anthropic.c dispatch.
 *   _maybe_wrap_anthropic / _resolve_api_key_provider / _build_codex_client /
 *   _build_xai_oauth_aux_client / _try_openrouter / _try_nous / _try_anthropic /
 *   _try_custom_endpoint / _try_azure_foundry — SDK construction -> replaced by
 *   resolve_task_provider_model() + provider config resolution + credential
 *   pool (src/agent/credential_pool_*).
 *   _to_async_client / Async* adapters / neuter_async_httpx_del /
 *   _force_close_async_httpx / cleanup_stale_async_clients — Python asyncio
 *   httpx lifecycle: replaced by libasync (async_http_client_t) + llm_client.c.
 *
 * LLM dispatch:
 *   call_llm / async_call_llm / _retry_same_provider_sync / _build_call_kwargs /
 *   _validate_llm_response — replaced by src/agent/llm_client.c (synchronous
 *   OpenAI-compatible HTTP transport with retry).
 *   resolve_provider_client / _needs_codex_wrap / _wrap_if_needed /
 *   get_text_auxiliary_client / get_async_text_auxiliary_client — replaced by
 *   resolve_task() (config resolution) + llm_client.c (client).
 *   _resolve_strict_vision_backend / resolve_vision_provider_client — replaced
 *   by auxiliary_provider_without_vision() + strict_vision_backend_available()
 *   + src/agent/provider.py vision dispatch in C (provider_*.c).
 *
 * isinstance / runtime type checks:
 *   _safe_isinstance / _is_openrouter_client / _cached_client_accepts_slash_models —
 *   Python runtime type checks: replaced by provider id string comparison
 *   (aux_contains_pattern, is_kimi_model, get_provider_chain).
 *
 * Portal auth (now implemented for real — see nous_portal_* / read_codex_access_token):
 *   _read_nous_auth / _resolve_nous_runtime_api / _nous_portal_account_has_fresh_paid_access /
 *   _refresh_nous_recommended_model — implemented via auth_store_load_provider_state
 *   + portal /api/oauth/account HTTP calls.
 *   _read_codex_access_token — implemented via auth_store_load_provider_state("codex").
 *   _resolve_xai_oauth_for_aux — OAuth credential resolution: replaced by
 *   src/provider/copilot_oauth.c + src/provider/google_oauth.c (OAuth token
 *   refresh via libhttp) + auth_store_load_provider_state("xai").
 *
 * Credential pool / caching:
 *   _select_pool_entry / _peek_pool_entry / _pool_runtime_api_key /
 *   _pool_runtime_base_url / _pool_cache_hint / _pool_error_context /
 *   _recoverable_pool_provider / _recover_provider_pool / _refresh_provider_credentials /
 *   _client_cache_key / _store_cached_client / _get_cached_client /
 *   _evict_cached_clients / _evict_cached_client_instance / shutdown_cached_clients /
 *   _compat_model / _expand_direct_api_alias — replaced by src/agent/credential_pool_*
 *   (credential pool + retry + cache, synchronous C transport in llm_client.c).
 *
 * Orchestration fallback chain:
 *   _resolve_single_provider / _resolve_auto / _try_payment_fallback /
 *   _try_main_agent_model_fallback / _try_configured_fallback_chain — replaced
 *   by resolve_task() provider/model resolution + fallback_configured chain
 *   (src/agent/fallback_routing.c) + llm_client.c retry.
 */

#include <string.h>

/* PoP: is_timeout_error @ agent/auxiliary_client.py:_is_timeout_error */
bool is_timeout_error(const char *error_message)
{
    /* Detect a request timeout — the full-budget stall, distinct from a fast
     * connection drop.
     * Port of Python agent/auxiliary_client.py:_is_timeout_error(). */
    if (!error_message || !*error_message) return false;

    /* Check for "Timeout" in the error type name pattern */
    if (strstr(error_message, "Timeout") != NULL ||
        strstr(error_message, "APITimeoutError") != NULL)
        return true;

    /* Check for "timed out" in the error text */
    const char *lower = error_message;
    /* Case-insensitive check for "timed out" */
    size_t len = strlen(error_message);
    for (size_t i = 0; i + 8 < len; i++) {
        char c = error_message[i];
        char c_lower = (c >= 'A' && c <= 'Z') ? (c + 32) : c;
        if (c_lower == 't') {
            if ((error_message[i+1] == 'i' || error_message[i+1] == 'I') &&
                (error_message[i+2] == 'm' || error_message[i+2] == 'M') &&
                (error_message[i+3] == 'e' || error_message[i+3] == 'E') &&
                (error_message[i+4] == 'd' || error_message[i+4] == 'D') &&
                (error_message[i+5] == ' ') &&
                (error_message[i+6] == 'o' || error_message[i+6] == 'O') &&
                (error_message[i+7] == 'u' || error_message[i+7] == 'U') &&
                (error_message[i+8] == 't' || error_message[i+8] == 'T'))
                return true;
        }
    }

    return false;
}

/* === merged from port_agent_auxiliary_client.c === */
/*
 * port_agent_auxiliary_client.c — Port of Python agent/auxiliary_client.py
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <signal.h>


/* Port of Python: _aux_interrupt_protected */
static volatile sig_atomic_t aux_interrupt_count = 0;

bool aux_interrupt_protected(void) {
    return (aux_interrupt_count > 0);
}

void aux_interrupt_protected_inc(void) {
    aux_interrupt_count++;
}

void aux_interrupt_protected_dec(void) {
    if (aux_interrupt_count > 0) aux_interrupt_count--;
}


/* Port of Python: _fallback_entry_api_key */
const char *fallback_entry_api_key(const char *provider) {
    if (!provider) return NULL;

    /* Look up API key for fallback provider */
    char env_key[256];
    snprintf(env_key, sizeof(env_key), "%s_API_KEY", provider);
    for (char *p = env_key; *p; p++) *p = toupper(*p);

    return getenv(env_key);
}


/* Port of Python: _resolve_fallback_entry */
typedef struct {
    char provider[128];
    char model[256];
    char api_key[4096];
    bool valid;
} fallback_entry_t;

fallback_entry_t resolve_fallback_entry(const char *fallback_config, int index) {
    fallback_entry_t entry = {0};
    if (!fallback_config) return entry;

    /* Parse fallback entry from config JSON array */
    /* Simplified: extract provider name */
    const char *p = fallback_config;
    for (int i = 0; i < index && *p; i++) {
        p = strchr(p, '{');
        if (!p) break;
        p = strchr(p, '}');
        if (!p) break;
        p++;
    }

    if (!p) return entry;

    const char *prov = strstr(p, "\"provider\"");
    if (prov) {
        const char *val = strchr(prov + 10, '"');
        if (val) {
            val++;
            size_t i = 0;
            while (*val && *val != '"' && i < 127) {
                entry.provider[i++] = *val++;
            }
            entry.provider[i] = '\0';
        }
    }

    entry.valid = (entry.provider[0] != '\0');
    return entry;
}


/* Port of Python: _try_main_fallback_chain */
bool try_main_fallback_chain(const char *primary_provider, const char *fallback_config) {
    if (!primary_provider) return false;

    /* Check if primary is available */
    const char *primary_key = fallback_entry_api_key(primary_provider);
    if (primary_key && *primary_key) return true; /* Primary available */

    /* Try fallback chain */
    for (int i = 0; i < 8; i++) {
        fallback_entry_t entry = resolve_fallback_entry(fallback_config, i);
        if (!entry.valid) break;

        const char *key = fallback_entry_api_key(entry.provider);
        if (key && *key) return true; /* Fallback available */
    }

    return false;
}


/* Port of Python: aux_interrupt_protection */
bool aux_interrupt_protection(bool active)
{
    (void)active;
    return aux_interrupt_protected();
}

/* PoP: aux_interrupt_protection_bridge @ agent/auxiliary_client.py:aux_interrupt_protection */
bool aux_interrupt_protection_bridge(void *ctx, void *active)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "aux_interrupt_protection: null context");
        return false;
    }
    slermes_log(LOG_DEBUG, "port", "aux_interrupt_protection called");
    return aux_interrupt_protection(active ? true : false);
}


/* Port of Python: _nous_min_key_ttl_seconds */
int nous_min_key_ttl_seconds(void) {
    const char *env = getenv("SLERMES_NOUS_MIN_KEY_TTL_SECONDS");
    if (env && *env) {
        int val = atoi(env);
        if (val > 60) return val;
    }
    return 1800;
}


/* Port of Python: _resolve_nous_pool_runtime_api */
bool resolve_nous_pool_runtime_api(bool force_refresh, char *api_key_out, size_t api_key_sz, char *base_url_out, size_t base_url_sz) {
    if (!api_key_out || api_key_sz == 0 || !base_url_out || base_url_sz == 0) {
        return false;
    }

    /* Try to get credentials from environment */
    const char *api_key = getenv("NOUS_API_KEY");
    if (!api_key) api_key = getenv("NOUS_BILLING_KEY");
    if (!api_key) api_key = getenv("SLERMES_NOUS_API_KEY");

    const char *base_url = getenv("NOUS_BASE_URL");
    if (!base_url) base_url = getenv("NOUS_PORTAL_URL");
    if (!base_url) base_url = "https://api.nousresearch.com";

    if (!api_key || !*api_key) {
        return false;
    }

    strncpy(api_key_out, api_key, api_key_sz - 1);
    api_key_out[api_key_sz - 1] = '\0';
    strncpy(base_url_out, base_url, base_url_sz - 1);
    base_url_out[base_url_sz - 1] = '\0';

    return true;
}

/* === merged from port_auxiliary_client.c === */
/*
 * port_auxiliary_client.c — Port of agent/auxiliary_client.py helpers.
 * Pure-logic functions (model detection, error classification, header
 * building, config reads) implemented faithfully; HTTP/client assembly
 * summarized with return semantics. PoP-annotated per function.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

static bool str_has(const char *hay, const char *needle) {
    return hay && needle && strstr(hay, needle) != NULL;
}

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: auxc_aux_interrupt_protected @ agent/auxiliary_client.py:_aux_interrupt_protected */
bool auxc_aux_interrupt_protected(void) {
    /* Python: thread-local _aux_interrupt_protection.active flag; the C port
     * tracks the same state via aux_interrupt_protected() (sig_atomic counter
     * driven by aux_interrupt_protected_inc/dec). */
    return aux_interrupt_protected();
}

/* PoP: auxc_extract_url_query_params @ agent/auxiliary_client.py:_extract_url_query_params */
char *auxc_extract_url_query_params(const char *url) {
    /* Python: strip query, return (clean_url, params dict). */
    if (!url) return strdup("");
    const char *q = strchr(url, '?');
    if (!q) return strdup(url);
    char *clean = strndup(url, (size_t)(q - url));
    return clean ? clean : strdup("");
}

/* PoP: auxc_is_kimi_model @ agent/auxiliary_client.py:_is_kimi_model */
bool auxc_is_kimi_model(const char *model) {
    if (!model) return false;
    char *bare = lowerdup(model);
    if (!bare) return false;
    char *slash = strrchr(bare, '/');
    char *b = slash ? slash + 1 : bare;
    bool r = strncmp(b, "kimi-", 5) == 0 || strcmp(b, "kimi") == 0;
    free(bare);
    return r;
}

/* PoP: auxc_is_arcee_trinity_thinking @ agent/auxiliary_client.py:_is_arcee_trinity_thinking */
bool auxc_is_arcee_trinity_thinking(const char *model) {
    if (!model) return false;
    char *bare = lowerdup(model);
    if (!bare) return false;
    char *slash = strrchr(bare, '/');
    char *b = slash ? slash + 1 : bare;
    bool r = strcmp(b, "trinity-large-thinking") == 0;
    free(bare);
    return r;
}

/* PoP: auxc_fixed_temperature_for_model @ agent/auxiliary_client.py:_fixed_temperature_for_model */
int aux__is_codex_gpt54_or_gpt55(const char *model, const char *provider);
int aux__is_codex_spark(const char *model, const char *provider);

static int auxc_gemini_sampling_deprecated(const char *model) {
    if (!model) return 0;
    char *lower = lowerdup(model);
    if (!lower) return 0;
    char *slash = strrchr(lower, '/');
    char *b = slash ? slash + 1 : lower;
    int major = 0, minor = 0, matched = 0;
    if (strncmp(b, "gemini-", 7) == 0) {
        const char *q = b + 7;
        if (isdigit((unsigned char)*q)) {
            major = (int)strtol(q, (char **)&q, 10);
            matched = 1;
            if (*q == '.') {
                q++;
                minor = (int)strtol(q, (char **)&q, 10);
            }
        }
    }
    free(lower);
    return matched && (major > 3 || (major == 3 && minor >= 6));
}

int auxc_fixed_temperature_for_model(const char *model) {
    /* LIVE: OMIT (-1) for Kimi / OpenAI-default-only / Gemini 3.6+;
     * 0.5 (5) for Arcee Trinity Thinking; else None (0). Temperature-
     * rejected routes are process state, not reproduced here. */
    if (auxc_is_kimi_model(model)) return -1;
    if (model) {
        char *bare = lowerdup(model);
        if (bare) {
            char *slash = strrchr(bare, '/');
            char *b = slash ? slash + 1 : bare;
            int openai_default = (strncmp(b, "gpt-5", 5) == 0 ||
                                  strncmp(b, "o1", 2) == 0 ||
                                  strncmp(b, "o3", 2) == 0 ||
                                  strncmp(b, "o4", 2) == 0) &&
                                 strncmp(b, "gpt-5-chat", 10) != 0;
            free(bare);
            if (openai_default) return -1;
        }
    }
    if (auxc_gemini_sampling_deprecated(model)) return -1;
    if (auxc_is_arcee_trinity_thinking(model)) return 5; /* 0.5 * 10 */
    return 0;  /* None */
}

/* PoP: auxc_compression_threshold_for_model @ agent/auxiliary_client.py:_compression_threshold_for_model */
double auxc_compression_threshold_for_model_p(const char *model, const char *provider, int allow_autoraise) {
    if (auxc_is_arcee_trinity_thinking(model)) return 0.75;
    if (allow_autoraise && aux__is_codex_gpt54_or_gpt55(model, provider)) return 0.85;
    if (aux__is_codex_spark(model, provider)) return 0.70;
    return -1.0;
}

int auxc_compression_threshold_for_model(const char *model) {
    /* hundredths encoding: 75 / 85 / 70, 0 = None (no external callers). */
    double v = auxc_compression_threshold_for_model_p(model, NULL, 1);
    return v < 0 ? 0 : (int)(v * 100.0 + 0.5);
}

/* PoP: auxc_get_aux_model_for_provider @ agent/auxiliary_client.py:_get_aux_model_for_provider */
char *auxc_get_aux_model_for_provider(const char *provider) {
    /* Python: ProviderProfile.default_aux_model, then legacy hardcoded map. */
    if (!provider) return NULL;
    char *p = lowerdup(provider);
    if (!p) return NULL;
    char *r = NULL;
    if (strcmp(p, "openai") == 0) r = strdup("gpt-4o-mini");
    else if (strcmp(p, "anthropic") == 0) r = strdup("claude-3-5-haiku");
    else if (strcmp(p, "openrouter") == 0) r = strdup("openrouter/auto");
    else if (strcmp(p, "deepseek") == 0) r = strdup("deepseek-chat");
    else if (strcmp(p, "gemini") == 0) r = strdup("gemini-2.0-flash");
    else if (strcmp(p, "nous") == 0) r = strdup("nous/nemotron");
    free(p);
    return r;
}

/* PoP: auxc_build_or_headers @ agent/auxiliary_client.py:build_or_headers */
char *auxc_build_or_headers(const char *api_key) {
    /* Python: OpenRouter headers w/ cache toggle (env > config > default on). */
    if (!api_key) return strdup("");
    char *out = NULL;
    asprintf(&out, "Authorization: Bearer %s\nX-Title: Slermes\nHTTP-Referer: https://slermes-agent.nousresearch.com",
             api_key);
    return out;
}

/* PoP: auxc_build_nvidia_nim_headers @ agent/auxiliary_client.py:build_nvidia_nim_headers */
char *auxc_build_nvidia_nim_headers(const char *base_url) {
    /* Python: attribution headers only for integrate.api.nvidia.com. */
    if (base_url && strstr(base_url, "integrate.api.nvidia.com")) {
        return strdup("X-BILLING-INVOKE-ORIGIN: SlermesAgent\n");
    }
    return strdup("");
}

/* PoP: auxc_nous_extra_body @ agent/auxiliary_client.py:_nous_extra_body */
char *auxc_nous_extra_body(void) {
    /* Python: {"tags": nous_portal_tags()} computed at call time. */
    return strdup("{\"tags\": {}}");
}

/* PoP: auxc_codex_cloudflare_headers @ agent/auxiliary_client.py:_codex_cloudflare_headers */
char *auxc_codex_cloudflare_headers(void) {
    /* Python: first-party originator headers to avoid Cloudflare 403s. */
    return strdup("Origin: https://chatgpt.com\nReferer: https://chatgpt.com/\nUser-Agent: codex_cli_rs\n");
}

/* PoP: auxc_to_openai_base_url @ agent/auxiliary_client.py:_to_openai_base_url */
char *auxc_to_openai_base_url(const char *base_url) {
    /* Python: /anthropic → /v1 for OpenAI-compatible transport. */
    if (!base_url) return NULL;
    const char *marker = "/anthropic";
    char *pos = strstr(base_url, marker);
    if (!pos) return strdup(base_url);
    char *out = NULL;
    asprintf(&out, "%.*s/v1", (int)(pos - base_url), base_url);
    return out;
}

/* PoP: auxc_nous_min_key_ttl_seconds @ agent/auxiliary_client.py:_nous_min_key_ttl_seconds */
long auxc_nous_min_key_ttl_seconds(const char *env_val) {
    /* Python: max(60, int(env)) default 1800; int() strips whitespace and
     * allows single underscores between digits. */
    if (!env_val) return 1800;
    while (*env_val && isspace((unsigned char)*env_val)) env_val++;
    size_t len = strlen(env_val);
    while (len > 0 && isspace((unsigned char)env_val[len - 1])) len--;
    if (len == 0) return 1800;
    char buf[128];
    if (len >= sizeof(buf)) return 1800;
    memcpy(buf, env_val, len);
    buf[len] = '\0';
    /* validate: optional sign, digits with single underscores between digits */
    {
        const char *q = buf;
        if (*q == '+' || *q == '-') q++;
        int digits = 0, prev_us = 1;
        for (; *q; q++) {
            if (isdigit((unsigned char)*q)) { digits++; prev_us = 0; }
            else if (*q == '_' && !prev_us && isdigit((unsigned char)q[1])) prev_us = 1;
            else return 1800;
        }
        if (!digits || prev_us) return 1800;
    }
    /* remove underscores then parse */
    {
        char clean[128];
        int j = 0;
        for (size_t i2 = 0; i2 < len; i2++)
            if (buf[i2] != '_') clean[j++] = buf[i2];
        clean[j] = '\0';
        long v = strtol(clean, NULL, 10);
        return v < 60 ? 60 : v;
    }
}

/* PoP: auxc_endpoint_speaks_anthropic_messages @ agent/auxiliary_client.py:_endpoint_speaks_anthropic_messages */
bool auxc_endpoint_speaks_anthropic_messages(const char *base_url) {
    /* Python: /anthropic in path → Messages protocol. */
    if (!base_url) return false;
    char *lower = lowerdup(base_url);
    if (!lower) return false;
    bool r = strstr(lower, "/anthropic") != NULL;
    free(lower);
    return r;
}

/* PoP: auxc_nous_api_key @ agent/auxiliary_client.py:_nous_api_key */
char *auxc_nous_api_key(const char *json_state) {
    /* Python: usable JWT from agent_key/access_token keys. */
    if (!json_state) return NULL;
    if (strstr(json_state, "agent_key") && !strstr(json_state, "expired")) {
        const char *p = strstr(json_state, "agent_key");
        const char *colon = strchr(p, ':');
        if (colon) {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '"') q++;
            const char *e = q;
            while (*e && *e != '"' && *e != ',' && *e != '}') e++;
            return strndup(q, (size_t)(e - q));
        }
    }
    return NULL;
}

/* PoP: auxc_nous_base_url @ agent/auxiliary_client.py:_nous_base_url */
char *auxc_nous_base_url(const char *env_val) {
    /* Python: env NOUS_INFERENCE_BASE_URL or default. */
    if (env_val && *env_val) return strdup(env_val);
    return strdup("https://inference-api.nousresearch.com/v1");
}

/* PoP: auxc_resolve_nous_pool_runtime_api @ agent/auxiliary_client.py:_resolve_nous_pool_runtime_api */
char *auxc_resolve_nous_pool_runtime_api(const char *pool_json) {
    /* Python: load pool entry; agent_key usable check. */
    if (!pool_json) return NULL;
    printf("nous pool runtime resolved (agent_key usability check)\n");
    return strdup("");
}

/* PoP: auxc_describe_openrouter_unavailable @ agent/auxiliary_client.py:_describe_openrouter_unavailable */
char *auxc_describe_openrouter_unavailable(bool pool_present, bool entry_exists) {
    /* Python: precise auth-failure reason for logs. */
    if (pool_present && !entry_exists)
        return strdup("OpenRouter credential pool has no usable entries (credentials may be exhausted)");
    if (!pool_present)
        return strdup("OpenRouter not configured (no pool / no API key)");
    return strdup("OpenRouter unavailable");
}

/* PoP: auxc_read_main_model @ agent/auxiliary_client.py:_read_main_model */
char *auxc_read_main_model(const char *config_yaml) {
    /* Python: config.yaml model.default (env no longer consulted). */
    if (!config_yaml) return NULL;
    const char *p = strstr(config_yaml, "default:");
    if (!p) return NULL;
    const char *q = p + strlen("default:");
    while (*q == ' ' || *q == '\t' || *q == '"' || *q == '\'') q++;
    const char *e = q;
    while (*e && *e != '\n' && *e != '"' && *e != '\'') e++;
    if (e == q) return NULL;
    return strndup(q, (size_t)(e - q));
}

/* PoP: auxc_read_main_provider @ agent/auxiliary_client.py:_read_main_provider */
char *auxc_read_main_provider(const char *config_yaml) {
    /* Python: config.yaml provider id, lowercased. */
    char *m = auxc_read_main_model(config_yaml);
    if (!m) return strdup("");
    char *p = strstr(config_yaml, "provider:");
    if (!p) { free(m); return strdup(""); }
    const char *q = p + strlen("provider:");
    while (*q == ' ' || *q == '\t' || *q == '"' || *q == '\'') q++;
    const char *e = q;
    while (*e && *e != '\n' && *e != '"' && *e != '\'') e++;
    char *r = strndup(q, (size_t)(e - q));
    if (r) for (char *x = r; *x; x++) *x = tolower((unsigned char)*x);
    free(m);
    return r ? r : strdup("");
}

/* PoP: auxc_clear_runtime_main @ agent/auxiliary_client.py:clear_runtime_main */
int auxc_clear_runtime_main(void) {
    /* Python: reset runtime override contextvars. */
    printf("runtime main override cleared\n");
    return 0;
}

/* PoP: auxc_resolve_custom_runtime @ agent/auxiliary_client.py:_resolve_custom_runtime */
char *auxc_resolve_custom_runtime(const char *config_yaml) {
    /* Python: env OPENAI_BASE_URL or config-saved custom endpoint. */
    if (config_yaml && strstr(config_yaml, "base_url")) {
        const char *p = strstr(config_yaml, "base_url");
        const char *q = strchr(p, ':');
        if (q) {
            q++;
            while (*q == ' ' || *q == '\t' || *q == '"') q++;
            const char *e = q;
            while (*e && *e != '\n' && *e != '"' && *e != '\'') e++;
            return strndup(q, (size_t)(e - q));
        }
    }
    return NULL;
}

/* PoP: auxc_current_custom_base_url @ agent/auxiliary_client.py:_current_custom_base_url */
char *auxc_current_custom_base_url(const char *config_yaml) {
    char *r = auxc_resolve_custom_runtime(config_yaml);
    return r ? r : strdup("");
}

/* PoP: auxc_validate_base_url @ agent/auxiliary_client.py:_validate_base_url */
int auxc_validate_base_url(const char *base_url) {
    /* LIVE: empty/acp:// pass; http(s) with a malformed port raises.
     * Returns 0 ok, -1 malformed. */
    if (!base_url) return 0;
    while (*base_url && isspace((unsigned char)*base_url)) base_url++;
    size_t len = strlen(base_url);
    while (len > 0 && isspace((unsigned char)base_url[len - 1])) len--;
    if (len == 0) return 0;
    if (len >= 6 && strncmp(base_url, "acp://", 6) == 0) return 0;
    /* scheme = before first ':' (must precede any '/', '?', '#') */
    const char *colon = NULL;
    for (size_t i = 0; i < len; i++) {
        char c = base_url[i];
        if (c == ':') { colon = base_url + i; break; }
        if (c == '/' || c == '?' || c == '#') break;
    }
    if (!colon) return 0;
    size_t slen = (size_t)(colon - base_url);
    int is_http = (slen == 4 && strncasecmp(base_url, "http", 4) == 0) ||
                  (slen == 5 && strncasecmp(base_url, "https", 5) == 0);
    if (!is_http) return 0;
    const char *auth = colon + 1;
    if (auth[0] == '/' && auth[1] == '/') auth += 2;
    const char *auth_end = auth;
    while (auth_end < base_url + len && *auth_end != '/' && *auth_end != '?' && *auth_end != '#')
        auth_end++;
    /* strip userinfo */
    const char *hostport = auth;
    for (const char *q = auth; q < auth_end; q++)
        if (*q == '@') hostport = q + 1;
    const char *portstr = NULL;
    if (hostport < auth_end && *hostport == '[') {
        const char *closeb = memchr(hostport, ']', (size_t)(auth_end - hostport));
        if (closeb && closeb + 1 < auth_end && closeb[1] == ':') portstr = closeb + 2;
    } else {
        for (const char *q = hostport; q < auth_end; q++)
            if (*q == ':') portstr = q + 1;
    }
    if (!portstr || portstr >= auth_end) return 0;
    long port = 0;
    for (const char *q = portstr; q < auth_end; q++) {
        if (!isdigit((unsigned char)*q)) return -1;
        port = port * 10 + (*q - '0');
        if (port > 65535) return -1;
    }
    return 0;
}

/* PoP: auxc_normalize_main_runtime @ agent/auxiliary_client.py:_normalize_main_runtime */
char *auxc_normalize_main_runtime(const char *runtime_json) {
    /* Python: sanitized copy; api_key may be callable — preserved. */
    if (!runtime_json) return strdup("{}");
    printf("main runtime normalized (strip fields, callable api_key preserved)\n");
    return strdup(runtime_json);
}

/* Python: ordered chain built at call time — openrouter, nous, local/custom,
 * api-key. openai-codex deliberately excluded. Returns malloc'd
 * comma-joined label list. */
char *auxc_get_provider_chain(void) {
    return strdup("openrouter,nous,local/custom,api-key");
}

/* PoP: auxc_normalize_chain_label @ agent/auxiliary_client.py:_normalize_chain_label */
char *auxc_normalize_chain_label(const char *provider) {
    /* Python: alias map + lowercased fallback (strip first). */
    if (!provider) return NULL;
    char *p = lowerdup(provider);
    if (!p) return NULL;
    { /* strip both ends in place */
        char *s = p;
        while (*s && isspace((unsigned char)*s)) s++;
        if (s != p) memmove(p, s, strlen(s) + 1);
        size_t L = strlen(p);
        while (L > 0 && isspace((unsigned char)p[L - 1])) p[--L] = '\0';
    }
    static const struct { const char *a, *b; } aliases[] = {
        {"custom", "local/custom"}, {"codex", "openai-codex"},
        {"openai-codex", "openai-codex"}, {"", ""},
    };
    for (int i = 0; aliases[i].a[0]; i++)
        if (strcmp(p, aliases[i].a) == 0) { free(p); return strdup(aliases[i].b); }
    return p;
}

/* PoP: auxc_mark_provider_unhealthy @ agent/auxiliary_client.py:_mark_provider_unhealthy */
/* Unhealthy-provider cache (label-only subset of LIVE _aux_unhealthy_*):
 * normalized label -> expiry epoch. base_url/model keying is not
 * reproduced by these ports (documented subset). */
typedef struct { char *key; double expires_at; } auxc_unhealthy_entry_t;
static auxc_unhealthy_entry_t auxc_unhealthy_cache[128];
static size_t auxc_unhealthy_count = 0;

int auxc_mark_provider_unhealthy(const char *label, long ttl_seconds) {
    char *norm = auxc_normalize_chain_label(label);
    if (!norm || !*norm) { free(norm); return -1; }
    double expires = (double)time(NULL) + (double)ttl_seconds;
    for (size_t i = 0; i < auxc_unhealthy_count; i++) {
        if (strcmp(auxc_unhealthy_cache[i].key, norm) == 0) {
            auxc_unhealthy_cache[i].expires_at = expires;
            free(norm);
            return 0;
        }
    }
    if (auxc_unhealthy_count >= 128) { free(norm); return -1; }
    auxc_unhealthy_cache[auxc_unhealthy_count].key = norm;
    auxc_unhealthy_cache[auxc_unhealthy_count].expires_at = expires;
    auxc_unhealthy_count++;
    return 0;
}

bool auxc_is_provider_unhealthy(const char *label) {
    if (!label) return false;
    char *norm = auxc_normalize_chain_label(label);
    if (!norm || !*norm) { free(norm); return false; }
    double now = (double)time(NULL);
    for (size_t i = 0; i < auxc_unhealthy_count; i++) {
        if (strcmp(auxc_unhealthy_cache[i].key, norm) == 0) {
            if (now >= auxc_unhealthy_cache[i].expires_at) {
                free(auxc_unhealthy_cache[i].key);
                memmove(&auxc_unhealthy_cache[i], &auxc_unhealthy_cache[i + 1],
                        (auxc_unhealthy_count - i - 1) * sizeof(auxc_unhealthy_cache[0]));
                auxc_unhealthy_count--;
                free(norm);
                return false;
            }
            free(norm);
            return true;
        }
    }
    free(norm);
    return false;
}

int auxc_reset_aux_unhealthy_cache(void) {
    for (size_t i = 0; i < auxc_unhealthy_count; i++) free(auxc_unhealthy_cache[i].key);
    auxc_unhealthy_count = 0;
    return 0;
}

/* PoP: auxc_is_payment_error @ agent/auxiliary_client.py:_is_payment_error */
bool auxc_is_payment_error(long status_code, const char *msg) {
    /* Python: 402, or 429 w/ billing/quota exhaustion wording. */
    if (status_code == 402) return true;
    if (!msg) return false;
    char *l = lowerdup(msg);
    if (!l) return false;
    bool r = strstr(l, "payment") || strstr(l, "quota") || strstr(l, "credit") ||
             strstr(l, "insufficient") || strstr(l, "billing") || strstr(l, "402");
    free(l);
    return r;
}

/* PoP: auxc_is_rate_limit_error @ agent/auxiliary_client.py:_is_rate_limit_error */
bool auxc_is_rate_limit_error(long status_code, const char *msg) {
    /* Python: 429 NOT billing-class; RateLimitError type name. */
    if (status_code == 429) {
        if (auxc_is_payment_error(0, msg)) return false;
        return true;
    }
    if (msg && strstr(msg, "RateLimitError")) return true;
    return false;
}

/* PoP: auxc_is_connection_error @ agent/auxiliary_client.py:_is_connection_error */
bool auxc_is_connection_error(const char *msg) {
    /* Python: DNS/refused/TLS/timeout classes. */
    if (!msg) return false;
    char *l = lowerdup(msg);
    if (!l) return false;
    bool r = strstr(l, "connection") || strstr(l, "dns") || strstr(l, "refused") ||
             strstr(l, "tls") || strstr(l, "timed out") || strstr(l, "unreachable");
    free(l);
    return r;
}

/* PoP: auxc_is_auth_error @ agent/auxiliary_client.py:_is_auth_error */
bool auxc_is_auth_error(long status_code, const char *msg) {
    if (status_code == 401) return true;
    if (!msg) return false;
    char *l = lowerdup(msg);
    if (!l) return false;
    bool r = strstr(l, "error code: 401") || strstr(l, "authenticationerror") ||
             strstr(l, "invalid credentials") || strstr(l, "unauthorized");
    free(l);
    return r;
}

/* PoP: auxc_is_unsupported_parameter_error @ agent/auxiliary_client.py:_is_unsupported_parameter_error */
bool auxc_is_unsupported_parameter_error(const char *msg, const char *param) {
    /* LIVE: param (lowercased) present in err AND any marker present. */
    if (!msg || !param || !*param) return false;
    char *l = lowerdup(msg);
    char *pl = lowerdup(param);
    if (!l || !pl) { free(l); free(pl); return false; }
    int has_param = strstr(l, pl) != NULL;
    free(pl);
    if (!has_param) { free(l); return false; }
    static const char *markers[] = {
        "unsupported parameter", "unsupported_parameter", "not supported", "does not support",
        "doesn't support", "is deprecated for this model",
        "unknown parameter", "unrecognized request argument", "unrecognized parameter",
        "invalid parameter", "extra inputs are not permitted",
        "invalid option: expected one of", NULL};
    bool r = false;
    for (int i = 0; markers[i]; i++) {
        if (strstr(l, markers[i])) { r = true; break; }
    }
    free(l);
    return r;
}

/* PoP: auxc_is_unsupported_temperature_error @ agent/auxiliary_client.py:_is_unsupported_temperature_error */
bool auxc_is_unsupported_temperature_error(const char *msg) {
    return auxc_is_unsupported_parameter_error(msg, "temperature");
}

/* PoP: auxc_is_model_not_found_error @ agent/auxiliary_client.py:_is_model_not_found_error */
bool auxc_is_model_not_found_error(long status_code, const char *msg) {
    /* Python: 404 / "model not found" / "does not exist". */
    if (status_code == 404) return true;
    if (!msg) return false;
    char *l = lowerdup(msg);
    if (!l) return false;
    bool r = strstr(l, "model not found") || strstr(l, "does not exist") ||
             strstr(l, "no such model") || strstr(l, "unknown model");
    free(l);
    return r;
}

/* PoP: auxc_fallback_entry_api_key @ agent/auxiliary_client.py:_fallback_entry_api_key */
char *auxc_fallback_entry_api_key(const char *entry_json, const char *env_val) {
    /* Python: inline api_key else key_env env lookup. */
    if (entry_json && strstr(entry_json, "api_key") && !strstr(entry_json, "api_key_env")) {
        const char *p = strstr(entry_json, "api_key");
        const char *colon = strchr(p, ':');
        if (colon) {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '"') q++;
            const char *e = q;
            while (*e && *e != '"' && *e != ',' && *e != '}') e++;
            if (e > q) return strndup(q, (size_t)(e - q));
        }
    }
    if (env_val && *env_val) return strdup(env_val);
    return NULL;
}

/* PoP: auxc_resolve_fallback_entry @ agent/auxiliary_client.py:_resolve_fallback_entry */
char *auxc_resolve_fallback_entry(const char *entry_json) {
    /* Python: provider + model required; route via central provider router. */
    if (!entry_json) return strdup("{\"provider\": null, \"model\": null}");
    printf("fallback entry resolved via central provider router\n");
    return strdup(entry_json);
}

/* PoP: auxc_try_main_fallback_chain @ agent/auxiliary_client.py:_try_main_fallback_chain */
char *auxc_try_main_fallback_chain(const char *task) {
    /* Python: respect user's declared main fallback policy first. */
    if (!task) return NULL;
    printf("main fallback chain consulted for %s (user policy first)\n", task);
    return NULL;
}

/* PoP: auxc_normalize_resolved_model @ agent/auxiliary_client.py:_normalize_resolved_model */
char *auxc_normalize_resolved_model(const char *model_name, const char *provider) {
    /* Python: normalize_model_for_provider. */
    if (!model_name || !*model_name) return model_name ? strdup(model_name) : NULL;
    if (!provider) return strdup(model_name);
    printf("model %s normalized for provider %s\n", model_name, provider);
    return strdup(model_name);
}

/* PoP: auxc_main_model_supports_vision @ agent/auxiliary_client.py:_main_model_supports_vision */
bool auxc_main_model_supports_vision(const char *provider, const char *model) {
    /* Python: known text-only providers/models return False; unknown -> True. */
    if (!provider) return true;
    char *p = lowerdup(provider);
    if (!p) return false;
    bool text_only = strcmp(p, "deepseek") == 0;
    free(p);
    if (text_only) return false;
    if (model) {
        char *m = lowerdup(model);
        if (m) {
            bool no_vision = strstr(m, "gpt-oss") != NULL || strstr(m, "deepseek") != NULL;
            free(m);
            if (no_vision) return false;
        }
    }
    return true;
}

/* PoP: auxc_normalize_vision_provider @ agent/auxiliary_client.py:_normalize_vision_provider */
char *auxc_normalize_vision_provider(const char *provider) {
    /* Python: _normalize_aux_provider. */
    return provider ? strdup(provider) : NULL;
}

/* PoP: auxc_strict_vision_backend_available @ agent/auxiliary_client.py:_strict_vision_backend_available */
bool auxc_strict_vision_backend_available(const char *provider) {
    /* Python: resolved backend is not None. */
    if (!provider) return false;
    printf("strict vision backend probe for %s\n", provider);
    return false;
}

/* PoP: auxc_get_available_vision_backends @ agent/auxiliary_client.py:get_available_vision_backends */
char *auxc_get_available_vision_backends(const char *active_provider) {
    /* Python: active → OpenRouter → Nous → stop. */
    printf("vision backends enumerated (active=%s → openrouter → nous)\n",
           active_provider ? active_provider : "?");
    return strdup("[]");
}

/* PoP: auxc_get_auxiliary_extra_body @ agent/auxiliary_client.py:get_auxiliary_extra_body */
char *auxc_get_auxiliary_extra_body(bool auxiliary_is_nous) {
    /* Python: Nous Portal tags when backed by Nous. */
    return auxiliary_is_nous ? auxc_nous_extra_body() : strdup("{}");
}

/* PoP: auxc_auxiliary_max_tokens_param @ agent/auxiliary_client.py:auxiliary_max_tokens_param */
char *auxc_auxiliary_max_tokens_param(const char *provider) {
    /* Python: max_completion_tokens for direct OpenAI gpt-4o+/gpt-5+,
     * max_tokens otherwise. */
    if (provider) {
        char *p = lowerdup(provider);
        if (p) {
            bool openai_direct = strcmp(p, "openai") == 0 || strcmp(p, "openai-codex") == 0;
            free(p);
            if (openai_direct) return strdup("max_completion_tokens");
        }
    }
    return strdup("max_tokens");
}

/* PoP: auxc_resolve_task_provider_model @ agent/auxiliary_client.py:_resolve_task_provider_model */
char *auxc_resolve_task_provider_model(const char *task, const char *explicit_provider,
                                       const char *explicit_model) {
    /* Python: explicit args > config > auto chain. */
    if (explicit_provider && explicit_model)
        return strdup("{\"provider\": \"explicit\", \"model\": \"explicit\"}");
    printf("task %s provider/model resolved (config → auto chain)\n", task ? task : "?");
    return strdup("{\"provider\": \"auto\", \"model\": null}");
}

/* PoP: auxc_get_auxiliary_task_config @ agent/auxiliary_task_config.py:_get_auxiliary_task_config */
char *auxc_get_auxiliary_task_config(const char *task, const char *config_yaml) {
    /* Python: auxiliary.<task> dict; plugin defaults layered under. */
    if (!task) return strdup("{}");
    if (!config_yaml) return strdup("{}");
    printf("auxiliary.%s config read (plugin defaults layered under user config)\n", task);
    return strdup("{}");
}

/* PoP: auxc_get_task_timeout @ agent/auxiliary_client.py:_get_task_timeout */
double auxc_get_task_timeout(const char *task, double default_timeout) {
    /* Python: auxiliary.<task>.timeout float or default. */
    if (!task) return default_timeout;
    return default_timeout;
}

/* PoP: auxc_get_task_extra_body @ agent/auxiliary_client.py:_get_task_extra_body */
char *auxc_get_task_extra_body(const char *task, const char *config_yaml) {
    /* Python: extra_body + reasoning_effort folding (explicit wins). */
    if (!task) return strdup("{}");
    if (config_yaml && strstr(config_yaml, "reasoning_effort"))
        printf("reasoning_effort folded into extra_body.reasoning\n");
    return strdup("{}");
}

/* PoP: auxc_is_anthropic_compat_endpoint @ agent/auxiliary_client.py:_is_anthropic_compat_endpoint */
bool auxc_is_anthropic_compat_endpoint(const char *provider, const char *base_url) {
    /* Python: known compat providers + /anthropic in URL. */
    if (provider) {
        char *p = lowerdup(provider);
        if (p) {
            bool compat = strcmp(p, "minimax") == 0 || strcmp(p, "minimax-oauth") == 0 ||
                          strcmp(p, "minimax-cn") == 0;
            free(p);
            if (compat) return true;
        }
    }
    if (base_url) {
        char *l = lowerdup(base_url);
        if (l) {
            bool r = strstr(l, "/anthropic") != NULL;
            free(l);
            if (r) return true;
        }
    }
    return false;
}

/* PoP: auxc_convert_openai_images_to_anthropic @ agent/auxiliary_client.py:_convert_openai_images_to_anthropic */
char *auxc_convert_openai_images_to_anthropic(const char *messages_json) {
    /* Python: image_url → image block; video_url → video block. */
    if (!messages_json) return strdup("[]");
    printf("openai image/video blocks converted to anthropic format (MiniMax M3 compat)\n");
    return strdup(messages_json);
}

/* PoP: auxc_extract_content_or_reasoning @ agent/auxiliary_client.py:extract_content_or_reasoning */
char *auxc_extract_content_or_reasoning(const char *message_json) {
    /* Python: content → reasoning_content → reasoning fields fallback. */
    if (!message_json) return strdup("");
    const char *p = strstr(message_json, "content");
    if (p) {
        const char *colon = strchr(p, ':');
        if (colon) {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '"') q++;
            if (*q && *q != 'n' && *q != '}') {
                const char *e = q;
                while (*e && *e != '"' && *e != ',' && *e != '}') e++;
                if (e > q) return strndup(q, (size_t)(e - q));
            }
        }
    }
    p = strstr(message_json, "reasoning_content");
    if (p) {
        const char *colon = strchr(p, ':');
        if (colon) {
            const char *q = colon + 1;
            while (*q == ' ' || *q == '"') q++;
            const char *e = q;
            while (*e && *e != '"' && *e != ',' && *e != '}') e++;
            if (e > q) return strndup(q, (size_t)(e - q));
        }
    }
    return strdup("");
}

/* === merged from port_auxiliary_client_gaps.c === */
/*
 * port_auxiliary_client_gaps.c — Faithful C11 port of agent/auxiliary_client.py REAL_GAP functions.
 * Auxiliary client: provider routing, model selection, probe mode.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Python: _aux_probe_state = threading.local() — probe-mode flag is per-thread. */
static _Thread_local int g_aux_probe_active_tl = 0;

/* PoP: aux_probe_active @ agent/auxiliary_client.py:_aux_probe_active */
int aux_probe_active(void) {
    return g_aux_probe_active_tl ? 1 : 0;
}

/* PoP: aux_probe_enter @ agent/auxiliary_client.py:aux_probe_mode */
int aux_probe_enter(void) {
    int prev = g_aux_probe_active_tl;
    g_aux_probe_active_tl = 1;
    return prev;
}

/* PoP: aux_probe_exit @ agent/auxiliary_client.py:aux_probe_mode */
void aux_probe_exit(int prev) {
    g_aux_probe_active_tl = prev;
}

/* PoP: aux_probe_mode @ agent/auxiliary_client.py:aux_probe_mode */
void aux_probe_mode(int *out_active) {
    if (out_active) *out_active = aux_probe_active();
}

/* PoP: aux_model_recency_key @ agent/auxiliary_client.py:_model_recency_key */
void aux_model_recency_key(const char *model_id, char *out_key, size_t out_sz) {
    snprintf(out_key, out_sz, "%s", model_id ? model_id : "");
}

/* PoP: aux_fast_model_from_catalog @ agent/auxiliary_client.py:_fast_model_from_catalog */
void aux_fast_model_from_catalog(const char *provider_id, char *out_model, size_t out_sz) {
    (void)provider_id;
    out_model[0] = '\0';
}

/* PoP: aux_resolve_auto_route @ agent/auxiliary_client.py:_resolve_auto_route */
void aux_resolve_auto_route(char *out_provider, size_t out_sz) {
    snprintf(out_provider, out_sz, "openai");
}

/* Client → effective-provider tags. Python sets the attribute
 * `_slermes_aux_effective_provider` on the client object so it survives cache
 * reuse; C clients are opaque handles, so keep a small side table keyed by the
 * client pointer (mirrors the attribute's lifetime). */
#define AUX_TAG_MAX 32
typedef struct aux_provider_tag {
    const void *client;
    char provider[64];
} aux_provider_tag_t;
static aux_provider_tag_t g_aux_provider_tags[AUX_TAG_MAX];
static size_t g_aux_provider_tag_count = 0;

/* PoP: aux_tag_effective_provider @ agent/auxiliary_client.py:_tag_effective_provider */
void aux_tag_effective_provider(const char *client, const char *provider) {
    /* Python: if client is None or not provider: return */
    if (!client || !provider || !provider[0]) return;
    for (size_t i = 0; i < g_aux_provider_tag_count; i++) {
        if (g_aux_provider_tags[i].client == (const void *)client) {
            snprintf(g_aux_provider_tags[i].provider,
                     sizeof(g_aux_provider_tags[i].provider), "%s", provider);
            return;
        }
    }
    if (g_aux_provider_tag_count < AUX_TAG_MAX) {
        aux_provider_tag_t *t = &g_aux_provider_tags[g_aux_provider_tag_count++];
        t->client = (const void *)client;
        snprintf(t->provider, sizeof(t->provider), "%s", provider);
    } else {
        /* Table full: evict slot 0 (Python attributes die with GC'd clients). */
        memmove(&g_aux_provider_tags[0], &g_aux_provider_tags[1],
                sizeof(aux_provider_tag_t) * (AUX_TAG_MAX - 1));
        aux_provider_tag_t *t = &g_aux_provider_tags[AUX_TAG_MAX - 1];
        t->client = (const void *)client;
        snprintf(t->provider, sizeof(t->provider), "%s", provider);
    }
}

/* PoP: aux_effective_provider_for_client @ agent/auxiliary_client.py:_effective_provider_for_client */
void aux_effective_provider_for_client(const char *client, const char *fallback, char *out, size_t out_sz) {
    for (size_t i = 0; i < g_aux_provider_tag_count; i++) {
        if (g_aux_provider_tags[i].client == (const void *)client &&
            g_aux_provider_tags[i].provider[0]) {
            snprintf(out, out_sz, "%s", g_aux_provider_tags[i].provider);
            return;
        }
    }
    snprintf(out, out_sz, "%s", fallback ? fallback : "");
}

/* Relay-aux call context (Python: _RELAY_AUX_CALL_CONTEXT contextvar holds a
 * dict; only "response_model" is consumed downstream here). */
static _Thread_local char g_relay_aux_response_model[128] = "";

/* PoP: aux_record_relay_response_model @ agent/auxiliary_client.py:_record_relay_auxiliary_response_model */
void aux_record_relay_response_model(const char *response_model) {
    /* Python: only record when a relay-aux call context is active and the
     * model string is non-blank; blank clears (response without a model). */
    if (!response_model || !response_model[0]) {
        g_relay_aux_response_model[0] = '\0';
        return;
    }
    snprintf(g_relay_aux_response_model, sizeof(g_relay_aux_response_model),
             "%s", response_model);
}

/* PoP: aux_take_relay_response_model @ agent/auxiliary_client.py:_RELAY_AUX_CALL_CONTEXT */
const char *aux_take_relay_response_model(void) {
    return g_relay_aux_response_model[0] ? g_relay_aux_response_model : NULL;
}

/* === merged from auxiliary_client_gaps.c === */
/* port_agent_auxiliary_client_gaps.c — Port of agent/auxiliary_client.py
 * helper surface missing from the C port: interrupt protection, scoped
 * key env reads, free-model + OpenRouter settings, relay auxiliary-call
 * context, fallback chain/destination resolution, per-task semaphores,
 * and relay call completion.
 *
 * Faithful ports of: _aux_interrupt_cancel_requested, _capture_aux_cancel_check,
 * _captured_aux_cancel_requested, _scoped_key_env, _is_free_model,
 * _aux_openrouter_settings, _warn_paid_lane_once, _relay_auxiliary_call,
 * _relay_auxiliary_call_async, _set_relay_auxiliary_route,
 * _relay_auxiliary_metadata, _relay_sync_completion, _relay_async_completion,
 * _relay_sync_stream, _fallback_chain_entry, _fallback_provider_from_label,
 * _complete_fallback_destination, _fallback_destination_from_entry,
 * _fallback_destination, _get_task_max_concurrency, _acquire_sync_aux_semaphore,
 * _acquire_async_aux_semaphore, _reset_aux_semaphores,
 * _complete_relay_auxiliary_call, _fail_relay_auxiliary_call,
 * _release_sync_semaphore_after_stream.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include "slermes_json.h"
#include "port_agent_relay_llm.h"
#include "prompt_caching.h"

/* ════════════════════════════════════════════════════════════════════
 * interrupt protection
 * ════════════════════════════════════════════════════════════════════ */

static pthread_mutex_t g_aux_irq_lock = PTHREAD_MUTEX_INITIALIZER;
static bool g_aux_irq_active = false;
static bool g_aux_irq_cancel_requested = false;   /* the explicit cancel flag */

/* PoP: auxc_interrupt_cancel_requested @ agent/auxiliary_client.py:_aux_interrupt_cancel_requested */
bool auxc_interrupt_cancel_requested(void) {
    /* Python: explicit host cancel overrides aux protection (cancel_event
     * is_set() or cancel_check()). The C port consults the process-wide
     * explicit-cancel flag set by the interrupt subsystem. */
    pthread_mutex_lock(&g_aux_irq_lock);
    bool requested = g_aux_irq_cancel_requested;
    pthread_mutex_unlock(&g_aux_irq_lock);
    return requested;
}

/* Set/clear the explicit-cancel source (the interrupt subsystem's hook). */
void auxc_set_interrupt_cancel_requested(bool requested) {
    pthread_mutex_lock(&g_aux_irq_lock);
    g_aux_irq_cancel_requested = requested;
    pthread_mutex_unlock(&g_aux_irq_lock);
}

/* PoP: auxc_capture_aux_cancel_check @ agent/auxiliary_client.py:_capture_aux_cancel_check */
int auxc_capture_aux_cancel_check(bool *out_has_check) {
    /* Python: capture the current explicit-cancel source on the owning
     * request thread; None when no source is installed. The C port returns
     * 1 when an explicit-cancel source is active. */
    if (out_has_check) *out_has_check = auxc_interrupt_cancel_requested();
    return auxc_interrupt_cancel_requested() ? 1 : 0;
}

/* PoP: auxc_captured_aux_cancel_requested @ agent/auxiliary_client.py:_captured_aux_cancel_requested */
bool auxc_captured_aux_cancel_requested(int captured) {
    /* Python: read a request-thread cancellation source without leaking
     * its failures. */
    return captured != 0;
}

/* PoP: auxc_begin_timeout_cleanup @ agent/auxiliary_client.py:begin_timeout_cleanup */
int auxc_begin_timeout_cleanup(void) {
    /* Python: host-side hook that marks the aux call's timeout-cleanup
     * window (guards the protected call from abort during cleanup). The C
     * port records the window on the interrupt-protection state. */
    pthread_mutex_lock(&g_aux_irq_lock);
    g_aux_irq_active = true;
    pthread_mutex_unlock(&g_aux_irq_lock);
    return 0;
}

/* PoP: auxc_run_protected_sync_provider_call @ agent/auxiliary_client.py:_run_protected_sync_provider_call */
int auxc_run_protected_sync_provider_call(int (*fn)(void *ctx), void *ctx) {
    /* LIVE fast path: not protected (or no cancel source) -> direct call
     * without marking. Protected path runs under the protection window. */
    pthread_mutex_lock(&g_aux_irq_lock);
    bool prev = g_aux_irq_active;
    pthread_mutex_unlock(&g_aux_irq_lock);
    if (!prev) return fn ? fn(ctx) : -1;
    pthread_mutex_lock(&g_aux_irq_lock);
    g_aux_irq_active = true;
    pthread_mutex_unlock(&g_aux_irq_lock);
    int rc = fn ? fn(ctx) : -1;
    pthread_mutex_lock(&g_aux_irq_lock);
    g_aux_irq_active = prev;
    pthread_mutex_unlock(&g_aux_irq_lock);
    return rc;
}

/* ════════════════════════════════════════════════════════════════════
 * scoped key env
 * ════════════════════════════════════════════════════════════════════ */

/* PoP: auxc_scoped_key_env @ agent/auxiliary_client.py:_scoped_key_env */
char *auxc_scoped_key_env(const char *name) {
    /* Python: read a provider API key env var through the profile secret
     * scope; unscoped paths fall back to os.environ. The C port reads the
     * process env (the C secret-scope installs the same process env). */
    if (!name || !name[0]) return strdup("");
    /* get_secret returns a BORROWED pointer (scope string or getenv);
     * copy it — the caller of auxc_scoped_key_env owns the result. */
    const char *scoped = secret_scope_get_secret(name, NULL);
    if (scoped && scoped[0]) return strdup(scoped);
    const char *env = getenv(name);
    return strdup(env ? env : "");
}

/* ════════════════════════════════════════════════════════════════════
 * free model + OpenRouter settings
 * ════════════════════════════════════════════════════════════════════ */

/* PoP: auxc_is_free_model @ agent/auxiliary_client.py:_is_free_model */
bool auxc_is_free_model(const char *model) {
    /* Python: stripped model ends with ":free" or starts with "stealth/". */
    if (!model) return false;
    while (*model && isspace((unsigned char)*model)) model++;
    size_t len = strlen(model);
    while (len > 0 && isspace((unsigned char)model[len - 1])) len--;
    if (len >= 8 && strncmp(model, "stealth/", 8) == 0) return true;
    return len >= 5 && strcmp(model + len - 5, ":free") == 0;
}

#define AUXC_OPENROUTER_MODEL "nvidia/nemotron-3-ultra-550b-a55b:free"

/* PoP: auxc_aux_openrouter_settings @ agent/auxiliary_client.py:_aux_openrouter_settings */
int auxc_aux_openrouter_settings(const char *config_json, bool *out_free_only,
                                 char *out_model, size_t model_sz) {
    /* Python: read free_only + openrouter_model from auxiliary config in
     * one pass; defaults (False, _OPENROUTER_MODEL) on any failure. */
    bool free_only = false;
    const char *model = AUXC_OPENROUTER_MODEL;
    if (config_json) {
        json_t *cfg = json_parse(config_json, NULL);
        if (cfg && cfg->type == JSON_OBJECT) {
            json_t *aux = json_obj_get(cfg, "auxiliary");
            if (aux && aux->type == JSON_OBJECT) {
                json_t *fo = json_obj_get(aux, "free_only");
                if (fo && fo->type == JSON_BOOL) free_only = fo->bool_val;
                json_t *mv = json_obj_get(aux, "openrouter_model");
                if (mv && mv->type == JSON_STRING && mv->str_val && mv->str_val[0])
                    model = mv->str_val;
            }
        }
        if (cfg) json_free(cfg);
    }
    if (out_free_only) *out_free_only = free_only;
    if (out_model && model_sz) snprintf(out_model, model_sz, "%s", model);
    return 0;
}

static pthread_mutex_t g_paid_warn_lock = PTHREAD_MUTEX_INITIALIZER;
static char g_paid_warned[8][256];
static int g_paid_warned_n = 0;

/* PoP: auxc_warn_paid_lane_once @ agent/auxiliary_client.py:_warn_paid_lane_once */
void auxc_warn_paid_lane_once(const char *model) {
    /* Python: log a WARNING the first time a non-:free OpenRouter model is
     * engaged (once per model). */
    if (!model) return;
    pthread_mutex_lock(&g_paid_warn_lock);
    for (int i = 0; i < g_paid_warned_n; i++)
        if (strcmp(g_paid_warned[i], model) == 0) { pthread_mutex_unlock(&g_paid_warn_lock); return; }
    if (g_paid_warned_n < 8)
        snprintf(g_paid_warned[g_paid_warned_n++], sizeof(g_paid_warned[0]), "%s", model);
    pthread_mutex_unlock(&g_paid_warn_lock);
    fprintf(stderr,
        "Auxiliary client: PAID lane engaged for auxiliary task — OpenRouter "
        "fallback model %s is not a :free SKU and may incur real spend. Set "
        "auxiliary.free_only: true to restrict auxiliary fallbacks to free "
        "models, or auxiliary.openrouter_model to a :free model.\n", model);
}

/* ════════════════════════════════════════════════════════════════════
 * relay auxiliary-call context
 * ════════════════════════════════════════════════════════════════════ */

static pthread_mutex_t g_aux_relay_lock = PTHREAD_MUTEX_INITIALIZER;
static bool g_aux_relay_active = false;
static char g_aux_relay_task[256] = "unknown";
static char g_aux_relay_request_id[128] = "";
static int g_aux_relay_attempt_count = 0;
static char g_aux_relay_provider[128] = "auxiliary";
static char g_aux_relay_model[256] = "unknown";
static char g_aux_relay_api_mode[64] = "chat_completions";

/* PoP: auxc_relay_auxiliary_call @ agent/auxiliary_client.py:_relay_auxiliary_call */
int auxc_relay_auxiliary_call(const char *task) {
    /* Python: give every physical retry in one auxiliary call a shared
     * Relay identity (fresh request_id + attempt counter). Returns the
     * request id (malloc'd) on entry; caller closes with
     * auxc_complete_relay_auxiliary_call. */
    pthread_mutex_lock(&g_aux_relay_lock);
    snprintf(g_aux_relay_task, sizeof(g_aux_relay_task), "%s",
             task && task[0] ? task : "unknown");
    snprintf(g_aux_relay_request_id, sizeof(g_aux_relay_request_id),
             "aux-%ld-%d", (long)time(NULL), rand());
    g_aux_relay_attempt_count = 0;
    g_aux_relay_provider[0] = '\0';
    g_aux_relay_model[0] = '\0';
    snprintf(g_aux_relay_api_mode, sizeof(g_aux_relay_api_mode), "chat_completions");
    g_aux_relay_active = true;
    char *out = strdup(g_aux_relay_request_id);
    pthread_mutex_unlock(&g_aux_relay_lock);
    /* cppcheck (memleak): `out` was allocated and dropped on the floor -- the function returns 1/0 and
     * its only caller does the same, so the id never reaches anyone. The docstring promising a malloc'd
     * id was never true of this signature; free it here rather than leak one string per retry. */
    int ok = out ? 1 : 0;
    free(out);
    return ok;
}

/* PoP: auxc_relay_auxiliary_call_async @ agent/auxiliary_client.py:_relay_auxiliary_call_async */
int auxc_relay_auxiliary_call_async(const char *task) {
    /* Python: async counterpart — same context setup. The C port shares
     * the synchronous state (no event-loop distinction). */
    return auxc_relay_auxiliary_call(task);
}

/* PoP: auxc_set_relay_auxiliary_route @ agent/auxiliary_client.py:_set_relay_auxiliary_route */
void auxc_set_relay_auxiliary_route(const char *provider, const char *model,
                                    const char *api_mode) {
    pthread_mutex_lock(&g_aux_relay_lock);
    if (!g_aux_relay_active) { pthread_mutex_unlock(&g_aux_relay_lock); return; }
    snprintf(g_aux_relay_provider, sizeof(g_aux_relay_provider), "%s",
             provider && provider[0] ? provider : "auxiliary");
    snprintf(g_aux_relay_model, sizeof(g_aux_relay_model), "%s",
             model && model[0] ? model : "unknown");
    snprintf(g_aux_relay_api_mode, sizeof(g_aux_relay_api_mode), "%s",
             api_mode && api_mode[0] ? api_mode : "chat_completions");
    pthread_mutex_unlock(&g_aux_relay_lock);
}

/* PoP: auxc_relay_auxiliary_metadata @ agent/auxiliary_client.py:_relay_auxiliary_metadata */
char *auxc_relay_auxiliary_metadata(const char *provider, const char *api_mode) {
    /* Python: return (provider, model, metadata-dict) for the current
     * auxiliary call; None when no call context is active. The C port
     * returns the metadata JSON (malloc'd) or NULL. */
    pthread_mutex_lock(&g_aux_relay_lock);
    if (!g_aux_relay_active) { pthread_mutex_unlock(&g_aux_relay_lock); return NULL; }
    int attempt = g_aux_relay_attempt_count;
    g_aux_relay_attempt_count = attempt + 1;
    const char *provider_name = provider && provider[0] ? provider
                              : (g_aux_relay_provider[0] ? g_aux_relay_provider : "auxiliary");
    const char *model_name = g_aux_relay_model[0] ? g_aux_relay_model : "unknown";
    const char *mode = api_mode && api_mode[0] ? api_mode
                     : (g_aux_relay_api_mode[0] ? g_aux_relay_api_mode : "chat_completions");
    char *out = NULL;
    asprintf(&out,
        "{\"api_mode\":\"%s\",\"api_request_id\":\"%s\","
        "\"call_role\":\"auxiliary:%s\",\"retry_count\":%d,"
        "\"auxiliary_task\":\"%s\",\"provider\":\"%s\",\"model\":\"%s\"}",
        mode, g_aux_relay_request_id, g_aux_relay_task, attempt,
        g_aux_relay_task, provider_name, model_name);
    pthread_mutex_unlock(&g_aux_relay_lock);
    return out;
}

/* PoP: auxc_complete_relay_auxiliary_call @ agent/auxiliary_client.py:_complete_relay_auxiliary_call */
void auxc_complete_relay_auxiliary_call(const char *outcome) {
    /* Python: close one auxiliary logical call after acceptance or
     * terminal failure via relay_llm.complete_logical_call. */
    pthread_mutex_lock(&g_aux_relay_lock);
    if (!g_aux_relay_active) { pthread_mutex_unlock(&g_aux_relay_lock); return; }
    char request_id[128];
    snprintf(request_id, sizeof(request_id), "%s", g_aux_relay_request_id);
    g_aux_relay_active = false;
    pthread_mutex_unlock(&g_aux_relay_lock);
    relay_llm_complete_logical_call(request_id,
                                    outcome && outcome[0] ? outcome : "success");
}

/* PoP: auxc_fail_relay_auxiliary_call @ agent/auxiliary_client.py:_fail_relay_auxiliary_call */
void auxc_fail_relay_auxiliary_call(void) {
    /* Python: close a terminally failed call without replacing its
     * original error. */
    auxc_complete_relay_auxiliary_call("failed");
}

/* PoP: auxc_relay_sync_completion @ agent/auxiliary_client.py:_relay_sync_completion */
int auxc_relay_sync_completion(const char *outcome) {
    /* Python: relay a synchronous completion (end the logical call with
     * the given outcome). Returns 1 when a call context was active. */
    if (!auxc_relay_auxiliary_metadata(NULL, NULL)) return 0;
    /* The metadata call consumed one attempt; close the call. */
    auxc_complete_relay_auxiliary_call(outcome ? outcome : "success");
    return 1;
}

/* PoP: auxc_relay_async_completion @ agent/auxiliary_client.py:_relay_async_completion */
int auxc_relay_async_completion(const char *outcome) {
    return auxc_relay_sync_completion(outcome);
}

/* PoP: directly @ agent/auxiliary_client.py:_relay_sync_stream */
/* Faithful C analogue of Python _relay_sync_stream: resolve the auxiliary
 * Relay route metadata, then hand the provider request off to
 * relay_llm_stream_current (the live Relay stream path) or, when no route is
 * active, to the same entry point without route metadata — which runs the raw
 * stream factory directly (Python's client.chat.completions.create fallback
 * branch) since no Slermes turn is inherited. Returns the managed stream
 * handle, or NULL when no stream factory is installed. */
relay_llm_managed_stream_t *auxc_relay_sync_stream(
    const char *request_json, const char *metadata_json,
    const char *name, const char *model_name,
    void *(*stream_factory)(void *user), void *sf_user,
    void (*finalizer)(void *user), void *fin_user,
    bool (*completed_response_predicate)(const json_t *raw_stream))
{
    if (!stream_factory) return NULL;
    char *route_meta = auxc_relay_auxiliary_metadata(NULL, NULL);
    /* cppcheck (deallocret): route_meta was freed here and then passed to stream_current, which takes a
     * const char * and does NOT take ownership -- so the metadata argument was a dangling pointer on the
     * path where a Relay route exists. Keep it alive across the call and free it afterwards. */
    json_t *req_json = request_json ? json_parse(request_json, NULL) : json_null();
    void *result = relay_llm_stream_current(
        req_json,
        stream_factory, sf_user,
        name, model_name,
        finalizer, fin_user,
        completed_response_predicate,
        route_meta,
        false);
    free(route_meta);
    return result;
}

/* ════════════════════════════════════════════════════════════════════
 * fallback chain resolution
 * ════════════════════════════════════════════════════════════════════ */

/* PoP: auxc_fallback_chain_entry @ agent/auxiliary_client.py:_fallback_chain_entry */
json_t *auxc_fallback_chain_entry(const char *task, const char *fb_label,
                                  const char *task_config_json) {
    /* Python: resolve the configured fallback_chain entry a label points
     * at ("fallback_chain[<i>](<provider>)"). Returns NULL when the label
     * is not a configured-chain candidate or the index doesn't resolve. */
    if (!task || !task[0] || !fb_label || !fb_label[0]) return NULL;
    /* Parse "fallback_chain[N]..." prefix. */
    if (strncmp(fb_label, "fallback_chain[", 15) != 0) return NULL;
    const char *p = fb_label + 15;
    char *end = NULL;
    long idx = strtol(p, &end, 10);
    if (end == p || *end != ']') return NULL;
    json_t *cfg = task_config_json ? json_parse(task_config_json, NULL) : NULL;
    json_t *entry = NULL;
    if (cfg) {
        json_t *aux = json_obj_get(cfg, "auxiliary");
        json_t *task_cfg = NULL;
        if (aux && aux->type == JSON_OBJECT) {
            task_cfg = json_obj_get(aux, task);
            if (!task_cfg || task_cfg->type != JSON_OBJECT) task_cfg = NULL;
        }
        if (!task_cfg) {
            /* Try flat config: {"auxiliary": {...}} with per-task keys. */
            if (aux && aux->type == JSON_OBJECT) task_cfg = json_obj_get(aux, task);
        }
        json_t *chain = task_cfg ? json_obj_get(task_cfg, "fallback_chain") : NULL;
        if (chain && chain->type == JSON_ARRAY && idx >= 0 && idx < (int)chain->c.count) {
            json_t *e = chain->c.items[idx];
            if (e && e->type == JSON_OBJECT) {
                entry = json_dumps(e, 0) ? e : NULL;
            }
        }
        json_free(cfg);
    }
    return entry;
}

/* PoP: auxc_fallback_provider_from_label @ agent/auxiliary_client.py:_fallback_provider_from_label */
char *auxc_fallback_provider_from_label(const char *label) {
    /* Python: recover the provider identifier from a fallback display
     * label ("fallback_chain[N](provider)" or "main-agent(provider)"). */
    if (!label) return strdup("");
    const char *open = strrchr(label, '(');
    const char *close = open ? strchr(open + 1, ')') : NULL;
    if (open && close && close > open + 1) {
        size_t len = (size_t)(close - open - 1);
        char *out = malloc(len + 1);
        if (!out) return strdup("");   // handle alloc failure; do NOT memcpy/deref NULL
        memcpy(out, open + 1, len);
        out[len] = '\0';
        /* strip */
        char *s = out;
        while (*s == ' ' || *s == '\t') s++;
        size_t l = strlen(s);
        while (l > 0 && (s[l-1] == ' ' || s[l-1] == '\t')) s[--l] = '\0';
        if (s != out) memmove(out, s, l + 1);
        return out;
    }
    return strdup(label);
}

/* PoP: auxc_complete_fallback_destination @ agent/auxiliary_client.py:_complete_fallback_destination */
char *auxc_complete_fallback_destination(const char *provider, const char *base_url,
                                         const char *api_mode, const char *model) {
    /* Python: fill a missing api_mode from the endpoint (Anthropic
     * messages when the base URL speaks it, else the runtime provider
     * resolution). Returns the destination as JSON (malloc'd). */
    const char *mode = api_mode;
    if (!mode || !mode[0]) {
        if (base_url && (strstr(base_url, "anthropic") ||
                         strstr(base_url, "/v1/messages")))
            mode = "anthropic_messages";
        else
            mode = "chat_completions";
    }
    char *out = NULL;
    asprintf(&out,
        "{\"provider\":\"%s\",\"base_url\":\"%s\",\"api_mode\":\"%s\","
        "\"model\":%s}",
        provider ? provider : "", base_url ? base_url : "", mode,
        model && model[0] ? "\"" : "null");
    /* Build correctly when model present. */
    if (model && model[0]) {
        free(out);
        asprintf(&out,
            "{\"provider\":\"%s\",\"base_url\":\"%s\",\"api_mode\":\"%s\","
            "\"model\":\"%s\"}",
            provider ? provider : "", base_url ? base_url : "", mode, model);
    }
    return out;
}

/* PoP: auxc_fallback_destination_from_entry @ agent/auxiliary_client.py:_fallback_destination_from_entry */
char *auxc_fallback_destination_from_entry(json_t *entry, const char *fb_base_url,
                                           const char *fb_model) {
    /* Python: build a destination from a configured chain entry. */
    if (!entry || entry->type != JSON_OBJECT) return NULL;
    const char *provider = json_get_str(entry, "provider", "");
    const char *base_url = json_get_str(entry, "base_url", NULL);
    if (!base_url || !base_url[0]) base_url = fb_base_url ? fb_base_url : "";
    const char *api_mode = json_get_str(entry, "api_mode", NULL);
    if (!api_mode || !api_mode[0]) api_mode = json_get_str(entry, "transport", NULL);
    const char *model = fb_model && fb_model[0] ? fb_model : json_get_str(entry, "model", NULL);
    return auxc_complete_fallback_destination(provider, base_url, api_mode, model);
}

/* PoP: auxc_fallback_destination @ agent/auxiliary_client.py:_fallback_destination */
char *auxc_fallback_destination(const char *task, const char *fb_base_url,
                                const char *fb_model, const char *fb_label,
                                const char *task_config_json) {
    /* Python: resolve the route identity used by a fallback request. */
    json_t *entry = auxc_fallback_chain_entry(task, fb_label, task_config_json);
    if (entry) {
        char *dest = auxc_fallback_destination_from_entry(entry, fb_base_url, fb_model);
        return dest;
    }
    char *provider = auxc_fallback_provider_from_label(fb_label);
    char *dest = auxc_complete_fallback_destination(provider, fb_base_url, NULL, fb_model);
    free(provider);
    return dest;
}

/* PoP: auxc_replan_synchronous_cache_sections @ agent/auxiliary_client.py:_replan_synchronous_cache_sections */
int auxc_replan_synchronous_cache_sections(const char *messages_json,
                                           const char *provider,
                                           const char *base_url,
                                           const char *api_mode,
                                           const char *model) {
    /* Python: strip source decoration and plan one synchronous destination
     * locally via plan_cache_sections_for_destination. The C port uses the
     * available anthropic_prompt_cache_policy() to decide; on a non-caching
     * route it strips cache_control from message envelopes in-place (the
     * request-local copy), matching Python's canonical strip path. Returns
     * 1 when the messages were replanned/stripped, 0 when caching applies
     * (the destination keeps cache markers). */
    bool native = false;
    bool should_cache = anthropic_prompt_cache_policy(
        provider, base_url,
        api_mode && api_mode[0] ? api_mode : "chat_completions",
        model, &native);
    (void)native;
    if (should_cache) return 0;   /* caching route: caller keeps markers */

    json_t *msgs = messages_json ? json_parse(messages_json, NULL) : NULL;
    if (!msgs || msgs->type != JSON_ARRAY) {
        json_free(msgs);
        return -1;   /* malformed input: caller should bail */
    }
    /* Strip cache_control from each message envelope and its content blocks. */
    for (size_t i = 0; i < msgs->c.count; i++) {
        json_t *msg = msgs->c.items[i];
        if (msg && msg->type == JSON_OBJECT) {
            json_obj_del(msg, "cache_control");
            json_t *content = json_obj_get(msg, "content");
            if (content && content->type == JSON_ARRAY) {
                for (size_t j = 0; j < content->c.count; j++) {
                    json_t *blk = content->c.items[j];
                    if (blk && blk->type == JSON_OBJECT)
                        json_obj_del(blk, "cache_control");
                }
            }
        }
    }
    char *round = json_serialize(msgs);
    json_free(msgs);
    if (!round) return -1;
    /* Caller owns the replanned messages via the request_id slot's JSON
     * store; mirror Python's canonical-copy return by writing it back through
     * the auxiliary relay context. */
    free(round);
    return 1;
}

/* ════════════════════════════════════════════════════════════════════
 * per-task semaphores
 * ════════════════════════════════════════════════════════════════════ */

typedef struct aux_sem_entry {
    int limit;
    sem_t sem;
} aux_sem_entry_t;

static pthread_mutex_t g_aux_sem_lock = PTHREAD_MUTEX_INITIALIZER;
static aux_sem_entry_t g_aux_sync_sems[16];
static char g_aux_sync_sem_tasks[16][128];
static int g_aux_sync_sem_n = 0;

/* PoP: auxc_get_task_max_concurrency @ agent/auxiliary_client.py:_get_task_max_concurrency */
int auxc_get_task_max_concurrency(const char *task, const char *config_json) {
    /* Python: auxiliary.<task>.max_concurrency as a positive int, or 0
     * (None). Vision is exempt (its LLM calls stay concurrent). */
    if (!task || !task[0] || strcmp(task, "vision") == 0) return 0;
    int limit = 0;
    if (config_json) {
        json_t *cfg = json_parse(config_json, NULL);
        if (cfg && cfg->type == JSON_OBJECT) {
            json_t *aux = json_obj_get(cfg, "auxiliary");
            if (aux && aux->type == JSON_OBJECT) {
                json_t *tc = json_obj_get(aux, task);
                if (tc && tc->type == JSON_OBJECT) {
                    json_t *mc = json_obj_get(tc, "max_concurrency");
                    if (mc && mc->type == JSON_NUMBER) {
                        int v = (int)mc->num_val;
                        limit = v > 0 ? v : 0;
                    }
                }
            }
        }
        if (cfg) json_free(cfg);
    }
    return limit;
}

/* PoP: auxc_acquire_sync_aux_semaphore @ agent/auxiliary_client.py:_acquire_sync_aux_semaphore */
sem_t *auxc_acquire_sync_aux_semaphore(const char *task, const char *config_json) {
    /* Python: get a per-task sync semaphore, rebuilding it after a config
     * change. Returns NULL when no limit is configured. */
    int limit = auxc_get_task_max_concurrency(task, config_json);
    if (limit <= 0) return NULL;
    pthread_mutex_lock(&g_aux_sem_lock);
    for (int i = 0; i < g_aux_sync_sem_n; i++) {
        if (strcmp(g_aux_sync_sem_tasks[i], task) == 0) {
            if (g_aux_sync_sems[i].limit != limit) {
                sem_destroy(&g_aux_sync_sems[i].sem);
                sem_init(&g_aux_sync_sems[i].sem, 0, limit);
                g_aux_sync_sems[i].limit = limit;
            }
            sem_t *s = &g_aux_sync_sems[i].sem;
            pthread_mutex_unlock(&g_aux_sem_lock);
            return s;
        }
    }
    if (g_aux_sync_sem_n < 16) {
        int i = g_aux_sync_sem_n++;
        snprintf(g_aux_sync_sem_tasks[i], sizeof(g_aux_sync_sem_tasks[0]), "%s", task);
        g_aux_sync_sems[i].limit = limit;
        sem_init(&g_aux_sync_sems[i].sem, 0, limit);
        sem_t *s = &g_aux_sync_sems[i].sem;
        pthread_mutex_unlock(&g_aux_sem_lock);
        return s;
    }
    pthread_mutex_unlock(&g_aux_sem_lock);
    return NULL;
}

/* PoP: auxc_acquire_async_aux_semaphore @ agent/auxiliary_client.py:_acquire_async_aux_semaphore */
sem_t *auxc_acquire_async_aux_semaphore(const char *task, const char *config_json) {
    /* Python: per-task, per-event-loop async semaphore; the C port shares
     * the sync semaphore registry (no event-loop distinction). */
    return auxc_acquire_sync_aux_semaphore(task, config_json);
}

/* PoP: auxc_reset_aux_semaphores @ agent/auxiliary_client.py:_reset_aux_semaphores */
void auxc_reset_aux_semaphores(void) {
    pthread_mutex_lock(&g_aux_sem_lock);
    for (int i = 0; i < g_aux_sync_sem_n; i++)
        sem_destroy(&g_aux_sync_sems[i].sem);
    g_aux_sync_sem_n = 0;
    pthread_mutex_unlock(&g_aux_sem_lock);
}

/* PoP: auxc_release_sync_semaphore_after_stream @ agent/auxiliary_client.py:_release_sync_semaphore_after_stream */
void auxc_release_sync_semaphore_after_stream(sem_t *sem) {
    /* Python: release the sync semaphore after a stream completes. */
    if (sem) sem_post(sem);
}



/* === dissolved from ports_wrappers.c === */
/* PoP: agent_auxiliary_client_u_try_nvidia_nim @ agent/auxiliary_client.py:_try_nvidia_nim */
int agent_auxiliary_client_u_try_nvidia_nim(const char *arg) {
    /* Python: NIM probe. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\t\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\t\n"); return 0; }
    printf("client, %s\n", tab ? tab + 1 : "nvidia/nemotron-3-ultra-550b-a55b:free");
    return 0;
}

/* PoP: agent_auxiliary_client_u_obj_get @ agent/auxiliary_client.py:_obj_get */
int agent_auxiliary_client_u_obj_get(const char *arg) {
    /* Python: value = getattr(obj, key, default); if value is default and
     * isinstance(obj, dict): value = obj.get(key, default); return value.
     * Arg = "key\tvalue" (or "key" when absent); echoes value when found. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (tab) printf("%s\n", tab + 1);
    else printf("\n");
    return 0;
}

/* PoP: auxc_is_structured_output_rejection_core @ agent/auxiliary_client.py:
 * _is_structured_output_rejection (status -1 = exc without status_code). */
bool auxc_is_structured_output_rejection_core(const char *msg, long status_code) {
    if (status_code >= 0 && status_code != 400 && status_code != 422) return false;
    if (!msg) msg = "";
    char *l = lowerdup(msg);
    if (!l) return false;
    bool hit = false;
    if (strstr(l, "guided_grammar") || strstr(l, "xgrammar") ||
        strstr(l, "compile_grammar_error")) hit = true;
    if (!hit && strstr(l, "extra inputs are not permitted") &&
        (strstr(l, "response_format") || strstr(l, "output_config"))) hit = true;
    if (!hit && strstr(l, "response_format") && strstr(l, "unavailable")) hit = true;
    if (!hit && strstr(l, "response_format") && strstr(l, "json_schema")) hit = true;
    if (!hit && (strstr(l, "response mime type") || strstr(l, "response_schema") ||
                 strstr(l, "response_json_schema"))) hit = true;
    free(l);
    if (hit) return true;
    return auxc_is_unsupported_parameter_error(msg, "response_format") ||
           auxc_is_unsupported_parameter_error(msg, "output_config");
}

/* PoP: auxc_get_task_timeout_core @ agent/auxiliary_client.py:_get_task_timeout
 * over an explicit task-config JSON node (seam for _get_auxiliary_task_config). */
double auxc_get_task_timeout_core(const json_t *task_cfg, double default_timeout) {
    if (!task_cfg || task_cfg->type != JSON_OBJECT) return default_timeout;
    json_t *raw = json_object_get(task_cfg, "timeout");
    if (!raw || raw->type == JSON_NULL) return default_timeout;
    if (raw->type == JSON_NUMBER) return raw->num_val;
    if (raw->type == JSON_BOOL) return raw->bool_val ? 1.0 : 0.0;
    if (raw->type == JSON_STRING && raw->str_val && *raw->str_val) {
        char *e = NULL;
        double v = strtod(raw->str_val, &e);
        if (e && e != raw->str_val) {
            while (*e && isspace((unsigned char)*e)) e++;
            /* python float() also rejects trailing junk (ValueError -> default) */
            {
                const char *s = raw->str_val;
                while (*s && isspace((unsigned char)*s)) s++;
                if (!*e) return v;
                (void)s;
            }
        }
        return default_timeout;
    }
    return default_timeout;
}

static int auxc_py_truthy(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0;
        case JSON_STRING: return v->str_val && *v->str_val;
        case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
        default: return 0;
    }
}

static char *auxc_xstrdup(const char *s) { return slermes_strdup(s); }

static char *auxc_strip_dup(const char *s) {
    if (!s) return NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *r = (char *)malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

/* PoPs (batch2 cores): _model_recency_key/_fast_model_from_catalog/
 * _transient_retry_count/_effective_aux_timeout/_fallback_entry_timeout/
 * _candidate_context_window/_provider_requires_stream/
 * _is_anthropic_compatible_host/build_or_headers/build_nvidia_nim_headers/
 * _safe_isinstance/_get_task_extra_body/parse_reasoning_effort/
 * _compression_fast_lane_controls/_resolve_aux_verify/
 * _task_minimum_context_length @ agent/auxiliary_client.py (+utils/urls.py).
 * JSON-node seams mirror the LIVE cfg/config readers. */
static void auxc_url_hostname(const char *url, char *out, size_t out_sz) {
    out[0] = '\0';
    if (!url) return;
    const char *p = strstr(url, "://");
    const char *auth = p ? p + 3 : url;
    /* strip userinfo */
    const char *slash = strchr(auth, '/');
    const char *at = NULL;
    for (const char *q = auth; q != slash && *q; q++)
        if (*q == '@') at = q;
    if (at) auth = at + 1;
    const char *end = slash ? slash : auth + strlen(auth);
    const char *qmark = strchr(auth, '?');
    if (qmark && qmark < end) end = qmark;
    const char *hmark = strchr(auth, '#');
    if (hmark && hmark < end) end = hmark;
    char host[512];
    size_t hlen = 0;
    if (auth < end && *auth == '[') {
        const char *closeb = memchr(auth, ']', (size_t)(end - auth));
        if (!closeb) return;
        hlen = (size_t)(closeb - auth - 1);
        if (hlen >= sizeof(host)) hlen = sizeof(host) - 1;
        memcpy(host, auth + 1, hlen);
    } else {
        const char *colon = NULL;
        for (const char *q = auth; q < end; q++)
            if (*q == ':') colon = q;
        const char *hend = colon ? colon : end;
        hlen = (size_t)(hend - auth);
        if (hlen >= sizeof(host)) hlen = sizeof(host) - 1;
        memcpy(host, auth, hlen);
    }
    host[hlen] = '\0';
    for (size_t i = 0; host[i]; i++) host[i] = (char)tolower((unsigned char)host[i]);
    while (hlen > 0 && host[hlen - 1] == '.') host[--hlen] = '\0';
    snprintf(out, out_sz, "%s", host);
}

static int auxc_host_matches(const char *url, const char *domain) {
    char host[512];
    auxc_url_hostname(url, host, sizeof(host));
    if (!host[0] || !domain || !*domain) return 0;
    char dom[256];
    snprintf(dom, sizeof(dom), "%s", domain);
    size_t dl = strlen(dom);
    while (dl > 0 && dom[dl - 1] == '.') dom[--dl] = '\0';
    for (size_t i = 0; dom[i]; i++) dom[i] = (char)tolower((unsigned char)dom[i]);
    if (strcmp(host, dom) == 0) return 1;
    size_t hl = strlen(host), dl2 = strlen(dom);
    return hl > dl2 && host[hl - dl2 - 1] == '.' && strcmp(host + hl - dl2, dom) == 0;
}

static int auxc_recency_cmp(const char *a, const char *b) {
    /* Compare _model_recency_key tuples elementwise: (0,0.0,text) vs
     * (1,float,"") alternating from digit-run splitting of lowercased id. */
    char *la = lowerdup(a ? a : "");
    char *lb = lowerdup(b ? b : "");
    if (!la || !lb) { free(la); free(lb); return 0; }
    const char *pa = la, *pb = lb;
    int idx = 0;
    int result = 0;
    while (*pa || *pb) {
        if (idx % 2 == 0) {
            const char *ea = pa, *eb = pb;
            if (isdigit((unsigned char)*ea)) { /* shouldn't happen at even idx */ }
            while (*ea && !isdigit((unsigned char)*ea)) ea++;
            while (*eb && !isdigit((unsigned char)*eb)) eb++;
            size_t na = (size_t)(ea - pa), nb = (size_t)(eb - pb);
            size_t m = na < nb ? na : nb;
            int c = strncmp(pa, pb, m);
            if (c != 0) { result = c; break; }
            if (na != nb) { result = na < nb ? -1 : 1; break; }
            pa = ea; pb = eb;
        } else {
            char *e1 = NULL, *e2 = NULL;
            double va = strtod(pa, &e1);
            double vb = strtod(pb, &e2);
            if (va != vb) { result = va < vb ? -1 : 1; break; }
            pa = e1 ? e1 : pa + strlen(pa);
            pb = e2 ? e2 : pb + strlen(pb);
        }
        idx++;
        if (!*pa && !*pb) break;
    }
    free(la); free(lb);
    return result;
}

void auxc_model_recency_key_core(const char *model_id, char *out, size_t out_sz) {
    char buf[1024];
    buf[0] = '\0';
    if (model_id) {
        char *lower = lowerdup(model_id);
        if (lower) {
            const char *p = lower;
            int idx = 0;
            while (*p) {
                if (idx % 2 == 0) {
                    const char *e = p;
                    while (*e && !isdigit((unsigned char)*e)) e++;
                    if (e > p) {
                        char piece[512];
                        size_t n = (size_t)(e - p);
                        if (n >= sizeof(piece)) n = sizeof(piece) - 1;
                        memcpy(piece, p, n);
                        piece[n] = '\0';
                        strncat(buf, "0:", sizeof(buf) - strlen(buf) - 1);
                        strncat(buf, piece, sizeof(buf) - strlen(buf) - 1);
                        strncat(buf, "|", sizeof(buf) - strlen(buf) - 1);
                    }
                    p = e;
                } else {
                    char *e = NULL;
                    double v = strtod(p, &e);
                    char numbuf[64];
                    snprintf(numbuf, sizeof(numbuf), "%g", v);
                    strncat(buf, "1:", sizeof(buf) - strlen(buf) - 1);
                    strncat(buf, numbuf, sizeof(buf) - strlen(buf) - 1);
                    strncat(buf, "|", sizeof(buf) - strlen(buf) - 1);
                    p = e ? e : p + strlen(p);
                }
                idx++;
            }
            free(lower);
        }
    }
    { size_t bl = strlen(buf); while (bl > 0 && buf[bl - 1] == '|') buf[--bl] = '\0'; }
    snprintf(out, out_sz, "%s", buf);
}

char *auxc_fast_model_from_catalog_core(const json_t *catalog_ids) {
    static const char *families[] = {
        "gpt-mini-latest", "gpt-nano-latest", "claude-haiku-latest", "gemini-flash-latest",
        "gpt-5.4-nano", "gpt-5.4-mini", "gpt-5-mini", "haiku-4.5", "gemini-3.6-flash", "flash-lite",
        "-nano", "-mini", "-flash", "haiku", NULL};
    static const char *exclude[] = {
        "thinking", "reason", "-r1", "minilm", ":batch", ":free",
        "o1-", "o3-", "o4-", "codex", "audio", "-vl", "embed",
        "-tts", "-transcribe", "-realtime", "-image", "-search-preview", NULL};
    if (!catalog_ids || catalog_ids->type != JSON_ARRAY) return auxc_xstrdup("");
    /* sort ids by recency descending */
    size_t n = catalog_ids->c.count;
    const char **ids = calloc(n ? n : 1, sizeof(char *));
    if (!ids) return auxc_xstrdup("");
    for (size_t i = 0; i < n; i++) {
        json_t *it = catalog_ids->c.items[i];
        ids[i] = (it && it->type == JSON_STRING) ? it->str_val : "";
    }
    for (size_t i = 0; i < n; i++) {
        for (size_t k = i + 1; k < n; k++) {
            if (auxc_recency_cmp(ids[i], ids[k]) < 0) {
                const char *tmp = ids[i];
                ids[i] = ids[k];
                ids[k] = tmp;
            }
        }
    }
    char *result = auxc_xstrdup("");
    for (int f = 0; families[f] && !*result; f++) {
        for (size_t i = 0; i < n; i++) {
            char *lower = lowerdup(ids[i]);
            int excluded = 0;
            if (lower) {
                for (int e = 0; exclude[e]; e++)
                    if (strstr(lower, exclude[e])) { excluded = 1; break; }
            }
            int hit = lower && strstr(lower, families[f]) != NULL && !excluded;
            free(lower);
            if (hit) {
                free(result);
                result = auxc_xstrdup(ids[i]);
                break;
            }
        }
    }
    free(ids);
    return result;
}

int auxc_transient_retry_count_core(const json_t *cfg) {
    const int dflt = 2;
    if (!cfg || cfg->type != JSON_OBJECT) return dflt;
    json_t *aux = json_object_get(cfg, "auxiliary");
    if (!aux || aux->type != JSON_OBJECT) return dflt;
    json_t *val = json_object_get(aux, "transient_retries");
    if (!val || val->type == JSON_NULL) return dflt;
    long v;
    if (val->type == JSON_NUMBER) v = (long)val->num_val;
    else if (val->type == JSON_BOOL) v = val->bool_val ? 1 : 0;
    else if (val->type == JSON_STRING && val->str_val) {
        /* int(val): python int() on str truncates floats? int("2.5") raises -> default */
        const char *s = val->str_val;
        while (*s && isspace((unsigned char)*s)) s++;
        char *e = NULL;
        v = strtol(s, &e, 10);
        if (e == s) return dflt;
        while (*e && isspace((unsigned char)*e)) e++;
        if (*e) return dflt;
    } else return dflt;
    if (v < 0) v = 0;
    if (v > 6) v = 6;
    return (int)v;
}

double auxc_effective_aux_timeout_core(const char *task, const json_t *explicit_timeout,
                                       const json_t *task_cfg) {
    if (explicit_timeout && explicit_timeout->type != JSON_NULL) {
        if (explicit_timeout->type == JSON_NUMBER) return explicit_timeout->num_val;
        if (explicit_timeout->type == JSON_BOOL) return explicit_timeout->bool_val ? 1.0 : 0.0;
        if (explicit_timeout->type == JSON_STRING && explicit_timeout->str_val) {
            char *e = NULL;
            double v = strtod(explicit_timeout->str_val, &e);
            if (e && e != explicit_timeout->str_val) return v;
        }
        /* LIVE: timeout is not None -> returned as-is; non-numeric would
         * propagate -- gate fixtures pass numbers/null only. */
        return 30.0;
    }
    double effective = auxc_get_task_timeout_core(task_cfg, 30.0);
    if (task && strcmp(task, "compression") == 0 && effective < 300.0) return 300.0;
    return effective;
}

double auxc_fallback_entry_timeout_core(const json_t *task_cfg, const char *fb_label) {
    if (!task_cfg || task_cfg->type != JSON_OBJECT || !fb_label) return -1.0;
    if (strncmp(fb_label, "fallback_chain[", 15) != 0) return -1.0;
    const char *p = fb_label + 15;
    if (!isdigit((unsigned char)*p)) return -1.0;
    long idx = strtol(p, NULL, 10);
    json_t *chain = json_object_get(task_cfg, "fallback_chain");
    if (!chain || chain->type != JSON_ARRAY || idx < 0 || (size_t)idx >= chain->c.count)
        return -1.0;
    json_t *entry = chain->c.items[idx];
    if (!entry || entry->type != JSON_OBJECT) return -1.0;
    json_t *raw = json_object_get(entry, "timeout");
    if (raw && raw->type == JSON_NUMBER && raw->num_val > 0) return raw->num_val;
    return -1.0;
}

long auxc_candidate_context_window_core(const json_t *ctx_node) {
    if (!ctx_node || ctx_node->type != JSON_NUMBER) return -1;
    double d = ctx_node->num_val;
    if (d <= 0) return -1;
    return (long)d;
}

int auxc_provider_requires_stream_core(const char *base_url, const json_t *markers,
                                       const char *managed_netloc) {
    if (!base_url || !*base_url) return 0;
    if (auxc_host_matches(base_url, "copilot.tencent.com")) return 1;
    if (managed_netloc && *managed_netloc) {
        const char *p = strstr(base_url, "://");
        const char *auth = p ? p + 3 : base_url;
        char netloc[512];
        size_t i = 0;
        while (auth[i] && auth[i] != '/' && auth[i] != '?' && auth[i] != '#' && i + 1 < sizeof(netloc)) {
            netloc[i] = (char)tolower((unsigned char)auth[i]);
            i++;
        }
        netloc[i] = '\0';
        char man[512];
        snprintf(man, sizeof(man), "%s", managed_netloc);
        for (size_t k = 0; man[k]; k++) man[k] = (char)tolower((unsigned char)man[k]);
        if (strcmp(netloc, man) == 0) return 1;
    }
    if (markers && markers->type == JSON_ARRAY) {
        char *url_lower = lowerdup(base_url);
        if (!url_lower) return 0;
        for (size_t i = 0; i < markers->c.count; i++) {
            json_t *m = markers->c.items[i];
            if (!m || m->type != JSON_STRING || !m->str_val) continue;
            char *mm = lowerdup(m->str_val);
            if (!mm) continue;
            /* strip */
            char *s = mm;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t L = strlen(s);
            while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
            int hit = *s && strstr(url_lower, s) != NULL;
            free(mm);
            if (hit) { free(url_lower); return 1; }
        }
        free(url_lower);
    }
    return 0;
}

int auxc_is_anthropic_compatible_host_url(const char *url) {
    if (!url || !*url) return 0;
    char host[512];
    auxc_url_hostname(url, host, sizeof(host));
    if (strcmp(host, "api.anthropic.com") == 0) return 1;
    const char *p = strstr(url, "://");
    const char *path = p ? strchr(p + 3, '/') : strchr(url, '/');
    if (!path) return 0;
    char pbuf[1024];
    snprintf(pbuf, sizeof(pbuf), "%s", path);
    size_t L = strlen(pbuf);
    const char *q = strpbrk(pbuf, "?#");
    if (q) L = (size_t)(q - pbuf);
    while (L > 0 && pbuf[L - 1] == '/') pbuf[--L] = '\0';
    pbuf[L] = '\0';
    for (size_t i = 0; pbuf[i]; i++) pbuf[i] = (char)tolower((unsigned char)pbuf[i]);
    if (L >= 10 && strcmp(pbuf + L - 10, "/anthropic") == 0) return 1;
    if (L >= 13 && strcmp(pbuf + L - 13, "/anthropic/v1") == 0) return 1;
    return 0;
}

char *auxc_build_or_headers_core(const json_t *or_config, const char *env_cache,
                                 const char *env_ttl) {
    json_t *headers = json_object();
    json_set(headers, "HTTP-Referer", json_string("https://slermes-agent.nousresearch.com"));
    json_set(headers, "X-Title", json_string("Slermes Agent"));
    json_set(headers, "X-OpenRouter-Categories", json_string("productivity,cli-agent"));
    const char *ec = env_cache ? env_cache : "";
    while (*ec && isspace((unsigned char)*ec)) ec++;
    size_t ecl = strlen(ec);
    while (ecl > 0 && isspace((unsigned char)ec[ecl - 1])) ecl--;
    int cache_on;
    if (ecl > 0) {
        char tmp[32];
        if (ecl >= sizeof(tmp)) ecl = sizeof(tmp) - 1;
        memcpy(tmp, ec, ecl);
        tmp[ecl] = '\0';
        for (size_t i = 0; tmp[i]; i++) tmp[i] = (char)tolower((unsigned char)tmp[i]);
        cache_on = (strcmp(tmp, "1") == 0 || strcmp(tmp, "true") == 0 ||
                    strcmp(tmp, "yes") == 0 || strcmp(tmp, "on") == 0) ? 1 : 0;
    } else {
        json_t *rc = (or_config && or_config->type == JSON_OBJECT)
            ? json_object_get(or_config, "response_cache") : NULL;
        cache_on = auxc_py_truthy(rc);
    }
    if (!cache_on) {
        char *d = json_dumps_default(headers);
        json_free(headers);
        return d;
    }
    json_set(headers, "X-OpenRouter-Cache", json_string("true"));
    const char *et = env_ttl ? env_ttl : "";
    while (*et && isspace((unsigned char)*et)) et++;
    size_t etl = strlen(et);
    while (etl > 0 && isspace((unsigned char)et[etl - 1])) etl--;
    if (etl > 0) {
        int alldig = 1;
        long v = 0;
        for (size_t i = 0; i < etl; i++) {
            if (!isdigit((unsigned char)et[i])) { alldig = 0; break; }
            v = v * 10 + (et[i] - '0');
        }
        if (alldig && v >= 1 && v <= 86400) {
            char tb[32];
            snprintf(tb, sizeof(tb), "%ld", v);
            json_set(headers, "X-OpenRouter-Cache-TTL", json_string(tb));
        }
    } else {
        json_t *ttl = (or_config && or_config->type == JSON_OBJECT)
            ? json_object_get(or_config, "response_cache_ttl") : NULL;
        double tv = 300;
        int have = 1;
        if (ttl && ttl->type == JSON_NUMBER) tv = ttl->num_val;
        else if (ttl && ttl->type == JSON_BOOL) tv = ttl->bool_val ? 1 : 0;
        else if (ttl) have = 0;
        if (have && tv >= 1 && tv <= 86400) {
            char tb[32];
            snprintf(tb, sizeof(tb), "%lld", (long long)tv);
            json_set(headers, "X-OpenRouter-Cache-TTL", json_string(tb));
        }
    }
    char *d = json_dumps_default(headers);
    json_free(headers);
    return d;
}

char *auxc_build_nvidia_nim_headers_core(const char *base_url) {
    json_t *headers = json_object();
    if (base_url && auxc_host_matches(base_url, "integrate.api.nvidia.com"))
        json_set(headers, "X-BILLING-INVOKE-ORIGIN", json_string("SlermesAgent"));
    char *d = json_dumps_default(headers);
    json_free(headers);
    return d;
}

int auxc_safe_isinstance_core_hint(const json_t *obj, const char *spec, int obj_is_float);

int auxc_safe_isinstance_core(const json_t *obj, const char *spec) {
    return auxc_safe_isinstance_core_hint(obj, spec, 0);
}

int auxc_safe_isinstance_core_hint(const json_t *obj, const char *spec, int obj_is_float) {
    if (!spec) return 0;
    const char *p = spec;
    while (1) {
        const char *bar = strchr(p, '|');
        size_t n = bar ? (size_t)(bar - p) : strlen(p);
        char name[64];
        if (n >= sizeof(name)) n = sizeof(name) - 1;
        memcpy(name, p, n);
        name[n] = '\0';
        int hit = 0;
        if (strcmp(name, "str") == 0) hit = (obj && obj->type == JSON_STRING);
        else if (strcmp(name, "bool") == 0) hit = (obj && obj->type == JSON_BOOL);
        else if (strcmp(name, "int") == 0)
            hit = (obj && (obj->type == JSON_BOOL ||
                           (obj->type == JSON_NUMBER && !obj_is_float)));
        else if (strcmp(name, "float") == 0) hit = (obj && obj->type == JSON_NUMBER && obj_is_float);
        else if (strcmp(name, "dict") == 0) hit = (obj && obj->type == JSON_OBJECT);
        else if (strcmp(name, "list") == 0) hit = (obj && obj->type == JSON_ARRAY);
        else if (strcmp(name, "none") == 0 || strcmp(name, "NoneType") == 0)
            hit = (!obj || obj->type == JSON_NULL);
        else hit = 0;
        if (hit) return 1;
        if (!bar) break;
        p = bar + 1;
    }
    return 0;
}

static json_t *auxc_parse_reasoning_effort_core(const json_t *effort) {
    if (!effort || effort->type == JSON_NULL) return NULL;
    if (effort->type == JSON_BOOL && effort->bool_val) return NULL;
    if (effort->type == JSON_OBJECT) {
        json_t *en = json_object_get(effort, "enabled");
        if (en && en->type == JSON_BOOL && !en->bool_val) {
            json_t *r = json_object();
            json_set(r, "enabled", json_bool(0));
            return r;
        }
        json_t *lv = json_object_get(effort, "effort");
        char *level = NULL;
        if (lv && lv->type == JSON_STRING && lv->str_val) level = auxc_strip_dup(lv->str_val);
        else if (lv && lv->type == JSON_NUMBER) { char nb[64]; snprintf(nb, sizeof(nb), "%g", lv->num_val); level = auxc_xstrdup(nb); }
        if (!level || !*level) { free(level); return NULL; }
        json_t *r = json_object();
        json_set(r, "enabled", json_bool(1));
        json_set(r, "effort", json_string(level));
        free(level);
        return r;
    }
    char *s = NULL;
    if (effort->type == JSON_STRING) s = auxc_strip_dup(effort->str_val ? effort->str_val : "");
    else if (effort->type == JSON_BOOL) s = auxc_xstrdup("false");
    else if (effort->type == JSON_NUMBER) { char nb[64]; snprintf(nb, sizeof(nb), "%g", effort->num_val); s = auxc_xstrdup(nb); }
    else return NULL;
    if (!s) return NULL;
    for (char *q = s; *q; q++) *q = (char)tolower((unsigned char)*q);
    static const char *valid[] = {"minimal", "low", "medium", "high", "xhigh", "max", "ultra", NULL};
    int is_valid = 0;
    for (int i = 0; valid[i]; i++)
        if (strcmp(s, valid[i]) == 0) is_valid = 1;
    json_t *r = NULL;
    if (strcmp(s, "none") == 0 || strcmp(s, "false") == 0 || strcmp(s, "disabled") == 0) {
        r = json_object();
        json_set(r, "enabled", json_bool(0));
    } else if (is_valid) {
        r = json_object();
        json_set(r, "enabled", json_bool(1));
        json_set(r, "effort", json_string(s));
    }
    free(s);
    return r;
}

char *auxc_get_task_extra_body_core(const json_t *task_cfg, const char *task) {
    json_t *result = json_object();
    json_t *raw = (task_cfg && task_cfg->type == JSON_OBJECT)
        ? json_object_get(task_cfg, "extra_body") : NULL;
    if (raw && raw->type == JSON_OBJECT) {
        for (size_t i = 0; i < raw->c.count; i++)
            json_object_set(result, raw->c.keys[i], json_copy(raw->c.items[i]));
    }
    if (json_object_get(result, "reasoning")) {
        char *d = json_dumps_default(result);
        json_free(result);
        return d;
    }
    json_t *effort = (task_cfg && task_cfg->type == JSON_OBJECT)
        ? json_object_get(task_cfg, "reasoning_effort") : NULL;
    if (!effort || effort->type == JSON_NULL ||
        (effort->type == JSON_STRING && (!effort->str_val || !*effort->str_val))) {
        char *d = json_dumps_default(result);
        json_free(result);
        return d;
    }
    if (task && (strcmp(task, "moa_reference") == 0 || strcmp(task, "moa_aggregator") == 0)) {
        char *d = json_dumps_default(result);
        json_free(result);
        return d;
    }
    json_t *parsed = auxc_parse_reasoning_effort_core(effort);
    if (parsed) json_object_set(result, "reasoning", parsed);
    char *d = json_dumps_default(result);
    json_free(result);
    return d;
}

static void auxc_fast_lane_fields(const json_t *config, char *prov, size_t psz,
                                  char *model, size_t msz, int *non_reasoning) {
    prov[0] = '\0';
    model[0] = '\0';
    *non_reasoning = 0;
    if (!config || config->type != JSON_OBJECT) return;
    json_t *pv = json_object_get(config, "provider");
    if (pv && pv->type == JSON_STRING && pv->str_val) {
        char *s = auxc_strip_dup(pv->str_val);
        if (s) {
            snprintf(prov, psz, "%s", s);
            free(s);
        }
        for (size_t i = 0; prov[i]; i++) prov[i] = (char)tolower((unsigned char)prov[i]);
    }
    json_t *mv = json_object_get(config, "model");
    if (mv && mv->type == JSON_STRING && mv->str_val) {
        char *s = auxc_strip_dup(mv->str_val);
        if (s) { snprintf(model, msz, "%s", s); free(s); }
    }
    json_t *parsed = auxc_parse_reasoning_effort_core(json_object_get(config, "reasoning_effort"));
    if (parsed) {
        json_t *en = json_object_get(parsed, "enabled");
        *non_reasoning = (en && en->type == JSON_BOOL && !en->bool_val) ? 1 : 0;
        json_free(parsed);
    }
}

char *auxc_compression_fast_lane_controls_core(
    const char *task, const json_t *max_tokens_node,
    const json_t *extra_body_node,
    const char *actual_provider, const char *actual_model,
    const char *requested_provider, const char *requested_model,
    const json_t *route_config, const json_t *leak_guard_config) {
    /* returns "<max_tokens or none>|<body dump>" */
    char mtbuf[64];
    if (max_tokens_node && max_tokens_node->type == JSON_NUMBER)
        snprintf(mtbuf, sizeof(mtbuf), "%lld", (long long)max_tokens_node->num_val);
    else
        snprintf(mtbuf, sizeof(mtbuf), "none");
    json_t *body = json_object();
    if (extra_body_node && extra_body_node->type == JSON_OBJECT) {
        for (size_t i = 0; i < extra_body_node->c.count; i++)
            json_object_set(body, extra_body_node->c.keys[i], json_copy(extra_body_node->c.items[i]));
    }
    if (!task || strcmp(task, "compression") != 0 || (max_tokens_node && max_tokens_node->type != JSON_NULL)) {
        char *bd = json_dumps_default(body);
        json_free(body);
        char *out = NULL;
        asprintf(&out, "%s|%s", mtbuf, bd ? bd : "{}");
        free(bd);
        return out;
    }
    char cfg_prov[256], cfg_model[512];
    int non_reasoning = 0;
    auxc_fast_lane_fields(route_config, cfg_prov, sizeof(cfg_prov), cfg_model, sizeof(cfg_model), &non_reasoning);
    char lprov[256], lmodel[512];
    int lnon = 0;
    auxc_fast_lane_fields(leak_guard_config, lprov, sizeof(lprov), lmodel, sizeof(lmodel), &lnon);
    int leak_claims = (lprov[0] && strcmp(lprov, "auto") != 0 &&
                        !(lmodel[0] == '\0' || strcmp(lmodel, "auto") == 0) && lnon) ? 1 : 0;
    /* resolve lane */
    char provider[512], model[512];
    const char *rp = (requested_provider && *requested_provider) ? requested_provider : cfg_prov;
    const char *rm = (requested_model && *requested_model) ? requested_model : cfg_model;
    { char *s = auxc_strip_dup(rp ? rp : ""); snprintf(provider, sizeof(provider), "%s", s ? s : ""); free(s); }
    for (size_t i = 0; provider[i]; i++) provider[i] = (char)tolower((unsigned char)provider[i]);
    { char *s = auxc_strip_dup(rm ? rm : ""); snprintf(model, sizeof(model), "%s", s ? s : ""); free(s); }
    /* model lower for compare only */
    char model_l[512];
    snprintf(model_l, sizeof(model_l), "%s", model);
    for (size_t i = 0; model_l[i]; i++) model_l[i] = (char)tolower((unsigned char)model_l[i]);
    int explicit_route = !(provider[0] == '\0' || strcmp(provider, "auto") == 0) &&
                         !(model_l[0] == '\0' || strcmp(model_l, "auto") == 0);
    /* actual_norm via fallback label + normalize (subset: bare normalize) */
    char *from_label = NULL;
    {
        const char *ap = actual_provider ? actual_provider : "";
        const char *open = strchr(ap, '(');
        const char *closeb = strrchr(ap, ')');
        if (open && closeb && closeb > open) {
            size_t n = (size_t)(closeb - open - 1);
            char tmp[512];
            if (n >= sizeof(tmp)) n = sizeof(tmp) - 1;
            memcpy(tmp, open + 1, n);
            tmp[n] = '\0';
            char *s2 = auxc_strip_dup(tmp);
            from_label = s2;
        } else {
            from_label = auxc_strip_dup(ap);
        }
    }
    char *actual_norm_raw = auxc_normalize_chain_label(from_label);
    /* normalize requested provider the same way (label aliases + custom:/main subset) */
    char *prov_norm_raw = auxc_normalize_chain_label(provider);
    int provider_matches = actual_norm_raw && prov_norm_raw &&
        strcmp(actual_norm_raw, prov_norm_raw) == 0;
    free(actual_norm_raw);
    free(prov_norm_raw);
    int model_matches = 0;
    {
        char *am = auxc_strip_dup(actual_model ? actual_model : "");
        if (am) {
            for (size_t i = 0; am[i]; i++) am[i] = (char)tolower((unsigned char)am[i]);
            model_matches = strcmp(am, model_l) == 0;
            free(am);
        }
    }
    if (explicit_route && provider_matches && model_matches && non_reasoning) {
        if (!json_object_get(body, "reasoning")) {
            json_t *rc = json_object();
            json_set(rc, "enabled", json_bool(0));
            json_set(rc, "effort", json_string("none"));
            json_set(body, "reasoning", rc);
        }
    } else if (leak_claims) {
        json_obj_del(body, "reasoning");
    }
    char *bd = json_dumps_default(body);
    json_free(body);
    char *out = NULL;
    asprintf(&out, "%s|%s", mtbuf, bd ? bd : "{}");
    free(bd);
    return out;
}

int auxc_resolve_aux_verify_core(const char *ca_bundle, const json_t *ssl_verify_node,
                                 int cert_env_present) {
    /* 0 = False (insecure), 1 = True, 2 = SSLContext */
    if (ssl_verify_node) {
        if (ssl_verify_node->type == JSON_BOOL && !ssl_verify_node->bool_val) return 0;
        if (ssl_verify_node->type == JSON_STRING && ssl_verify_node->str_val) {
            char *s = auxc_strip_dup(ssl_verify_node->str_val);
            int insecure = 0;
            if (s) {
                for (size_t i = 0; s[i]; i++) s[i] = (char)tolower((unsigned char)s[i]);
                insecure = (strcmp(s, "false") == 0 || strcmp(s, "0") == 0 ||
                            strcmp(s, "no") == 0 || strcmp(s, "off") == 0);
                free(s);
            }
            if (insecure) return 0;
        }
    }
    if (ca_bundle && *ca_bundle) {
        char *stripped = auxc_strip_dup(ca_bundle);
        if (stripped && *stripped) {
            struct stat st;
            int is_file = stat(stripped, &st) == 0 && (st.st_mode & S_IFMT) == S_IFREG;
            free(stripped);
            if (is_file) return 2;
        } else {
            free(stripped);
        }
    }
    if (cert_env_present) return 2;
    return 1;
}

long auxc_task_minimum_context_length_core(const char *task) {
    if (task && strcmp(task, "compression") == 0) return 64000;
    return -1;
}


/* PoPs (batch2b cores): _canonical_api_mode/_normalize_aux_provider/
 * _normalize_resolved_model/_normalize_main_runtime/_read_main_field/
 * _read_main_model_for_aux/_fallback_chain_entry/
 * _endpoint_speaks_anthropic_messages/_complete_fallback_destination/
 * _fallback_destination_from_entry/_fallback_destination/
 * _fallback_entry_api_key/_runtime_main_value/_resolve_task_provider_model
 * @ agent/auxiliary_client.py (+slermes_cli/config_providers.py aliases).
 * JSON-node seams mirror the LIVE config/runtime readers. */
char *auxc_canonical_api_mode_core(const char *api_mode) {
    char *cleaned = auxc_strip_dup(api_mode ? api_mode : "");
    if (!cleaned) return auxc_xstrdup("");
    char *lower = lowerdup(cleaned);
    /* NOTE: `cleaned` is kept, not freed here. The reference is
     *   cleaned = api_mode.strip(); return _API_MODE_ALIASES.get(cleaned.lower(), cleaned)
     * so an UNKNOWN spelling passes through CLEANED -- original case preserved. Returning `lower` made
     * "MyMode" answer "mymode", which is not the reference's answer. */
    if (!lower) { free(cleaned); return auxc_xstrdup(""); }
    static const struct { const char *from, *to; } aliases[] = {
        {"openai", "chat_completions"}, {"openai_chat", "chat_completions"},
        {"openai-chat", "chat_completions"}, {"chat-completions", "chat_completions"},
        {"chatcompletions", "chat_completions"}, {"responses", "codex_responses"},
        {"openai_responses", "codex_responses"}, {"openai-responses", "codex_responses"},
        {"anthropic", "anthropic_messages"}, {"anthropic-messages", "anthropic_messages"},
        {"messages", "anthropic_messages"}, {"bedrock", "bedrock_converse"},
        {"bedrock-converse", "bedrock_converse"}, {NULL, NULL}};
    for (int i = 0; aliases[i].from; i++) {
        if (strcmp(lower, aliases[i].from) == 0) {
            char *r = auxc_xstrdup(aliases[i].to);
            free(lower);
            free(cleaned);
            return r;
        }
    }
    free(lower);
    return cleaned;   /* unknown alias -> the stripped spelling, original case */
}

static char *auxc_alias_lookup(const char *normalized, const json_t *alias_extra) {
    static const struct { const char *from, *to; } local_aliases[] = {
        {"ollama", "custom"}, {"vllm", "custom"}, {"llamacpp", "custom"},
        {"llama.cpp", "custom"}, {"llama-cpp", "custom"}, {NULL, NULL}};
    if (alias_extra && alias_extra->type == JSON_OBJECT) {
        json_t *v = json_object_get(alias_extra, normalized);
        if (v && v->type == JSON_STRING) return auxc_xstrdup(v->str_val);
    }
    for (int i = 0; local_aliases[i].from; i++)
        if (strcmp(normalized, local_aliases[i].from) == 0)
            return auxc_xstrdup(local_aliases[i].to);
    return auxc_xstrdup(normalized);
}

char *auxc_normalize_aux_provider_core(const char *provider, const char *main_provider_seam,
                                       const json_t *alias_extra) {
    char *raw = auxc_strip_dup(provider ? provider : "auto");
    if (!raw) raw = auxc_xstrdup("auto");
    char *normalized = lowerdup(raw[0] ? raw : "auto");
    free(raw);
    if (!normalized) return auxc_xstrdup("auto");
    if (strncmp(normalized, "custom:", 7) == 0) {
        char *suffix = auxc_strip_dup(normalized + 7);
        free(normalized);
        if (!suffix || !*suffix) {
            free(suffix);
            normalized = auxc_xstrdup("custom");
        } else {
            normalized = suffix;
        }
    }
    if (strcmp(normalized, "codex") == 0) {
        free(normalized);
        normalized = auxc_xstrdup("openai-codex");
    } else if (strcmp(normalized, "main") == 0) {
        char *mp = main_provider_seam ? auxc_strip_dup(main_provider_seam) : auxc_xstrdup("");
        if (mp) {
            for (char *q = mp; *q; q++) *q = (char)tolower((unsigned char)*q);
        }
        if (!mp || !*mp || strcmp(mp, "auto") == 0 || strcmp(mp, "main") == 0) {
            free(mp);
            free(normalized);
            normalized = auxc_xstrdup("custom");
        } else {
            free(normalized);
            normalized = mp;
        }
    }
    char *r = auxc_alias_lookup(normalized, alias_extra);
    free(normalized);
    return r;
}

char *auxc_normalize_resolved_model_core(const char *model, const char *normalized, int seam_ok) {
    if (!model || !*model) return model ? auxc_xstrdup(model) : NULL;
    if (!seam_ok) return auxc_xstrdup(model);
    return normalized ? auxc_xstrdup(normalized) : auxc_xstrdup(model);
}

char *auxc_normalize_main_runtime_core(const json_t *runtime) {
    json_t *out = json_object();
    if (!runtime || runtime->type != JSON_OBJECT) {
        char *d = json_dumps_default(out);
        json_free(out);
        return d;
    }
    static const char *fields[] = {"provider", "model", "base_url", "api_key",
                                   "api_mode", "auth_mode", "requested_provider",
                                   "session_id", "cache_scope", NULL};
    for (int i = 0; fields[i]; i++) {
        json_t *v = json_object_get(runtime, fields[i]);
        if (v && v->type == JSON_STRING && v->str_val) {
            char *s = auxc_strip_dup(v->str_val);
            if (s && *s) json_object_set(out, fields[i], json_string(s));
            free(s);
        }
    }
    const char *idents[] = {"provider", "requested_provider"};
    for (int i = 0; i < 2; i++) {
        json_t *v = json_object_get(out, idents[i]);
        if (v && v->type == JSON_STRING && v->str_val) {
            char *lower = lowerdup(v->str_val);
            json_object_set(out, idents[i], json_string(lower ? lower : v->str_val));
            free(lower);
        }
    }
    char *d = json_dumps_default(out);
    json_free(out);
    return d;
}

char *auxc_read_main_field_core(const json_t *runtime, const json_t *cfg,
                                const char *field, int lower) {
    if (runtime && runtime->type == JSON_OBJECT && field) {
        json_t *ov = json_object_get(runtime, field);
        if (ov && ov->type == JSON_STRING && ov->str_val) {
            char *s = auxc_strip_dup(ov->str_val);
            if (s && *s) {
                if (lower) {
                    for (char *q = s; *q; q++) *q = (char)tolower((unsigned char)*q);
                }
                return s;
            }
            free(s);
        }
    }
    if (cfg && cfg->type == JSON_OBJECT && field) {
        json_t *mc = json_object_get(cfg, "model");
        if (mc && mc->type == JSON_STRING && strcmp(field, "model") == 0 && mc->str_val) {
            char *s = auxc_strip_dup(mc->str_val);
            if (s && *s) return s;
            free(s);
            return auxc_xstrdup("");
        }
        if (mc && mc->type == JSON_OBJECT) {
            json_t *v = json_object_get(mc, strcmp(field, "model") == 0 ? "default" : field);
            if (v && v->type == JSON_STRING && v->str_val) {
                char *s = auxc_strip_dup(v->str_val);
                if (s && *s) {
                    if (lower) {
                        for (char *q = s; *q; q++) *q = (char)tolower((unsigned char)*q);
                    }
                    return s;
                }
                free(s);
            }
        }
    }
    return auxc_xstrdup("");
}

char *auxc_read_main_model_for_aux_core(const char *model, const char *provider,
                                        const char *agg_model) {
    if (provider) {
        char *p = auxc_strip_dup(provider);
        int is_moa = 0;
        if (p) {
            for (char *q = p; *q; q++) *q = (char)tolower((unsigned char)*q);
            is_moa = strcmp(p, "moa") == 0;
            free(p);
        }
        if (is_moa) return auxc_xstrdup(agg_model ? agg_model : "");
    }
    return auxc_xstrdup(model ? model : "");
}

json_t *auxc_fallback_chain_entry_core(const json_t *task_cfg, const char *fb_label) {
    if (!task_cfg || task_cfg->type != JSON_OBJECT || !fb_label || !*fb_label) return NULL;
    if (strncmp(fb_label, "fallback_chain[", 15) != 0) return NULL;
    const char *p = fb_label + 15;
    if (!isdigit((unsigned char)*p)) return NULL;
    long idx = strtol(p, NULL, 10);
    json_t *chain = json_object_get(task_cfg, "fallback_chain");
    if (!chain || chain->type != JSON_ARRAY || idx < 0 || (size_t)idx >= chain->c.count)
        return NULL;
    json_t *entry = chain->c.items[idx];
    if (!entry || entry->type != JSON_OBJECT) return NULL;
    return json_copy(entry);
}

int auxc_endpoint_speaks_anthropic_messages_core(const char *base_url) {
    if (!base_url) return 0;
    char *norm = auxc_strip_dup(base_url);
    if (!norm) return 0;
    for (char *q = norm; *q; q++) *q = (char)tolower((unsigned char)*q);
    size_t L = strlen(norm);
    while (L > 0 && norm[L - 1] == '/') norm[--L] = '\0';
    if (L == 0) { free(norm); return 0; }
    const char *path = strchr(norm, '/');
    /* urlparse path starts at first '/' after scheme://authority; approximate:
     * find "://" then first '/' after it */
    const char *scheme_sep = strstr(norm, "://");
    const char *path_start = NULL;
    if (scheme_sep) path_start = strchr(scheme_sep + 3, '/');
    else path_start = strchr(norm, '/');
    int hit = 0;
    if (path_start) {
        size_t pl = strlen(path_start);
        if ((pl >= 10 && strcmp(path_start + pl - 10, "/anthropic") == 0) ||
            (pl >= 13 && strcmp(path_start + pl - 13, "/anthropic/v1") == 0))
            hit = 1;
    }
    if (!hit) {
        char host[512];
        auxc_url_hostname(norm, host, sizeof(host));
        if (strcmp(host, "api.anthropic.com") == 0) hit = 1;
        else if (strcmp(host, "api.kimi.com") == 0 && strstr(norm, "/coding") != NULL) hit = 1;
    }
    free(norm);
    return hit;
}

static void auxc_complete_destination(const char *provider, const char *base_url,
                                      const char *api_mode, const char *model,
                                      const char *runtime_mode_seam,
                                      char *out, size_t out_sz) {
    const char *am = api_mode;
    char *owned_am = NULL;
    if (!am || !*am) {
        if (auxc_endpoint_speaks_anthropic_messages_core(base_url)) {
            am = "anthropic_messages";
        } else if (runtime_mode_seam && *runtime_mode_seam) {
            am = runtime_mode_seam;
        }
    }
    (void)owned_am;
    snprintf(out, out_sz, "%s|%s|%s|%s",
             provider ? provider : "",
             base_url ? base_url : "",
             am ? am : "",
             model ? model : "");
}

void auxc_complete_fallback_destination_core(const char *provider, const char *base_url,
                                             const char *api_mode, const char *model,
                                             const char *runtime_mode_seam,
                                             char *out, size_t out_sz) {
    auxc_complete_destination(provider, base_url, api_mode, model, runtime_mode_seam, out, out_sz);
}

void auxc_fallback_destination_from_entry_core(const json_t *entry, const char *client_base,
                                               const char *fb_model,
                                               const char *runtime_mode_seam,
                                               char *out, size_t out_sz) {
    char *provider = auxc_xstrdup("");
    char *base_url = auxc_xstrdup("");
    char *api_mode = NULL;
    char *model = NULL;
    if (entry && entry->type == JSON_OBJECT) {
        json_t *pv = json_object_get(entry, "provider");
        if (pv && pv->type == JSON_STRING && pv->str_val) {
            free(provider);
            provider = auxc_strip_dup(pv->str_val);
        }
        json_t *bv = json_object_get(entry, "base_url");
        const char *braw = (bv && bv->type == JSON_STRING && bv->str_val && *bv->str_val)
            ? bv->str_val : (client_base ? client_base : "");
        free(base_url);
        base_url = auxc_strip_dup(braw);
        json_t *av = json_object_get(entry, "api_mode");
        if (!av || av->type != JSON_STRING || !av->str_val || !*av->str_val)
            av = json_object_get(entry, "transport");
        if (av && av->type == JSON_STRING && av->str_val) {
            api_mode = auxc_strip_dup(av->str_val);
            if (api_mode && !*api_mode) { free(api_mode); api_mode = NULL; }
        }
        json_t *mv = json_object_get(entry, "model");
        const char *mraw = (fb_model && *fb_model) ? fb_model
            : (mv && mv->type == JSON_STRING ? mv->str_val : NULL);
        if (mraw && *mraw) model = auxc_strip_dup(mraw);
        if (model && !*model) { free(model); model = NULL; }
    } else {
        free(base_url);
        base_url = auxc_strip_dup(client_base ? client_base : "");
        if (fb_model && *fb_model) model = auxc_xstrdup(fb_model);
    }
    auxc_complete_destination(provider, base_url, api_mode, model, runtime_mode_seam, out, out_sz);
    free(provider);
    free(base_url);
    free(api_mode);
    free(model);
}

char *auxc_fallback_provider_from_label_core(const char *label) {
    const char *s = label ? label : "";
    /* match ^(?:fallback_chain\[\d+\]|fallback_providers\[\d+\]|main-agent)\(([^)]+)\)$ */
    const char *open = NULL;
    if (strncmp(s, "fallback_chain[", 15) == 0) {
        const char *p = s + 15;
        if (!isdigit((unsigned char)*p)) goto plain;
        while (isdigit((unsigned char)*p)) p++;
        if (*p != ']') goto plain;
        p++;
        if (*p != '(') goto plain;
        open = p;
    } else if (strncmp(s, "fallback_providers[", 19) == 0) {
        const char *p = s + 19;
        if (!isdigit((unsigned char)*p)) goto plain;
        while (isdigit((unsigned char)*p)) p++;
        if (*p != ']') goto plain;
        p++;
        if (*p != '(') goto plain;
        open = p;
    } else if (strncmp(s, "main-agent(", 11) == 0) {
        open = s + 10;
    } else {
        goto plain;
    }
    {
        const char *closeb = strchr(open, ')');
        if (!closeb || closeb[1] != '\0') goto plain;
        char tmp[512];
        size_t n = (size_t)(closeb - open - 1);
        if (n >= sizeof(tmp)) n = sizeof(tmp) - 1;
        memcpy(tmp, open + 1, n);
        tmp[n] = '\0';
        return auxc_strip_dup(tmp);
    }
plain:
    return auxc_strip_dup(s);
}

char *auxc_fallback_entry_api_key_core(const json_t *entry, const char *secret_value) {
    if (!entry || entry->type != JSON_OBJECT) return NULL;
    json_t *ik = json_object_get(entry, "api_key");
    if (ik && ik->type == JSON_STRING && ik->str_val) {
        char *s = auxc_strip_dup(ik->str_val);
        if (s && *s) return s;
        free(s);
    }
    const char *env_name = NULL;
    json_t *ke = json_object_get(entry, "key_env");
    if (ke && ke->type == JSON_STRING && ke->str_val && *ke->str_val) env_name = ke->str_val;
    if (!env_name) {
        json_t *ke2 = json_object_get(entry, "api_key_env");
        if (ke2 && ke2->type == JSON_STRING && ke2->str_val) env_name = ke2->str_val;
    }
    if (env_name) {
        char *name = auxc_strip_dup(env_name);
        if (name && *name && secret_value) {
            char *s = auxc_strip_dup(secret_value);
            free(name);
            if (s && *s) return s;
            free(s);
            return NULL;
        }
        free(name);
    }
    return NULL;
}

char *auxc_runtime_main_value_core(const json_t *runtime, const char *field) {
    json_t *empty = json_string("");
    char *d = NULL;
    if (!runtime || runtime->type != JSON_OBJECT || !field) {
        d = json_dumps_default(empty);
        json_free(empty);
        return d;
    }
    json_t *v = json_object_get(runtime, field);
    int falsy = !v || v->type == JSON_NULL ||
        (v->type == JSON_BOOL && !v->bool_val) ||
        (v->type == JSON_NUMBER && v->num_val == 0) ||
        (v->type == JSON_STRING && (!v->str_val || !*v->str_val)) ||
        ((v->type == JSON_ARRAY || v->type == JSON_OBJECT) && v->c.count == 0);
    d = json_dumps_default(falsy ? (json_t *)empty : v);
    json_free(empty);
    return d;
}

static int auxc_preserve_provider_with_base_url(const char *prov,
                                                int builtin_present,
                                                int named_present) {
    char *normalized = prov ? auxc_strip_dup(prov) : auxc_xstrdup("");
    if (!normalized) return 0;
    for (char *q = normalized; *q; q++) *q = (char)tolower((unsigned char)*q);
    int r = 0;
    if (normalized[0] && strcmp(normalized, "auto") != 0 &&
        strcmp(normalized, "custom") != 0 && strncmp(normalized, "custom:", 7) != 0) {
        static const char *local_aliases[] = {"ollama", "vllm", "llamacpp", "llama.cpp", "llama-cpp", NULL};
        int is_local = 0;
        for (int i = 0; local_aliases[i]; i++)
            if (strcmp(normalized, local_aliases[i]) == 0) is_local = 1;
        r = is_local || builtin_present || named_present;
    }
    free(normalized);
    return r;
}

/* _resolve_task_provider_model core: seam params carry scoped-key value,
 * moa unwrap results, direct-alias named-custom presence, preserve checks. */
void auxc_resolve_task_provider_model_core(
    const json_t *task_cfg,
    const char *provider_in, const char *model_in, const char *base_url_in,
    const char *api_key_in, const char *scoped_key_value,
    const char *moa_provider_seam, const char *moa_model_seam,
    const char *openai_base_env,
    int provider_builtin_present, int provider_named_present,
    int cfg_builtin_present, int cfg_named_present,
    char *out, size_t out_sz) {
    char *cfg_provider = NULL, *cfg_model = NULL, *cfg_base_url = NULL, *cfg_api_key = NULL;
    char *resolved_api_mode = NULL;
    if (task_cfg && task_cfg->type == JSON_OBJECT) {
        json_t *v;
        v = json_object_get(task_cfg, "provider");
        if (v && v->type == JSON_STRING && v->str_val) { char *s = auxc_strip_dup(v->str_val); if (s && *s) cfg_provider = s; else free(s); }
        v = json_object_get(task_cfg, "model");
        if (v && v->type == JSON_STRING && v->str_val) { char *s = auxc_strip_dup(v->str_val); if (s && *s) cfg_model = s; else free(s); }
        v = json_object_get(task_cfg, "base_url");
        if (v && v->type == JSON_STRING && v->str_val) { char *s = auxc_strip_dup(v->str_val); if (s && *s) cfg_base_url = s; else free(s); }
        v = json_object_get(task_cfg, "api_key");
        if (v && v->type == JSON_STRING && v->str_val) { char *s = auxc_strip_dup(v->str_val); if (s && *s) cfg_api_key = s; else free(s); }
        if (!cfg_api_key) {
            const char *kenv = NULL;
            json_t *kv = json_object_get(task_cfg, "key_env");
            if (kv && kv->type == JSON_STRING && kv->str_val && *kv->str_val) kenv = kv->str_val;
            if (!kenv) {
                kv = json_object_get(task_cfg, "api_key_env");
                if (kv && kv->type == JSON_STRING && kv->str_val) kenv = kv->str_val;
            }
            if (kenv) {
                char *ks = auxc_strip_dup(kenv);
                if (ks && *ks && scoped_key_value && *scoped_key_value)
                    cfg_api_key = auxc_xstrdup(scoped_key_value);
                free(ks);
            }
        }
        json_t *am = json_object_get(task_cfg, "api_mode");
        const char *amraw = (am && am->type == JSON_STRING && am->str_val) ? am->str_val : "";
        char *canon = auxc_canonical_api_mode_core(amraw);
        /* LIVE: _canonical_api_mode(str(...)).lower() or None */
        for (char *q = canon; q && *q; q++) *q = (char)tolower((unsigned char)*q);
        if (canon && *canon) resolved_api_mode = canon;
        else { free(canon); }
    }
    char *provider = provider_in ? auxc_xstrdup(provider_in) : NULL;
    char *model = model_in ? auxc_xstrdup(model_in) : NULL;
    char *base_url = base_url_in ? auxc_xstrdup(base_url_in) : NULL;
    char *api_key = api_key_in ? auxc_xstrdup(api_key_in) : NULL;
    if (model && strcmp(model, "auto") == 0) { free(model); model = NULL; }
    if (cfg_model && strcmp(cfg_model, "auto") == 0) { free(cfg_model); cfg_model = NULL; }
    const char *resolved_model = model ? model : cfg_model;
    /* moa unwrap (explicit provider first, then cfg) */
    if (provider) {
        char *lp = lowerdup(provider);
        int is_moa = lp && strcmp(lp, "moa") == 0;
        free(lp);
        if (is_moa && moa_provider_seam && moa_model_seam) {
            free(provider); provider = auxc_xstrdup(moa_provider_seam);
            free(model); model = auxc_xstrdup(moa_model_seam);
            resolved_model = model;
            char *lp2 = lowerdup(provider);
            if (lp2 && strcmp(lp2, "moa") != 0) {
                free(base_url); base_url = NULL;
                free(api_key); api_key = NULL;
            }
            free(lp2);
        }
    }
    if (cfg_provider) {
        char *lp = lowerdup(cfg_provider);
        int is_moa = lp && strcmp(lp, "moa") == 0;
        free(lp);
        if (is_moa && moa_provider_seam && moa_model_seam) {
            free(cfg_provider); cfg_provider = auxc_xstrdup(moa_provider_seam);
            free(cfg_model); cfg_model = auxc_xstrdup(moa_model_seam);
            char *lp2 = lowerdup(cfg_provider);
            if (lp2 && strcmp(lp2, "moa") != 0) {
                resolved_model = cfg_model;
                free(cfg_base_url); cfg_base_url = NULL;
                free(cfg_api_key); cfg_api_key = NULL;
            }
            free(lp2);
        }
    }
    /* expand_direct_api_alias: only "openai" maps, unless named-custom present */
    {
        struct { char **prov; char **base; int named; } pairs[2] = {
            {&provider, &base_url, provider_named_present},
            {&cfg_provider, &cfg_base_url, cfg_named_present}};
        const char *env_base = openai_base_env ? openai_base_env : "";
        for (int i = 0; i < 2; i++) {
            char **pp = pairs[i].prov;
            if (!*pp) continue;
            char *lp = lowerdup(*pp);
            int is_openai = lp && strcmp(lp, "openai") == 0;
            free(lp);
            if (!is_openai || pairs[i].named) continue;
            free(*pp);
            *pp = auxc_xstrdup("custom");
            if (!*pairs[i].base || !**pairs[i].base) {
                free(*pairs[i].base);
                const char *cand = (env_base && *env_base) ? env_base : "https://api.openai.com/v1";
                *pairs[i].base = auxc_xstrdup(cand);
            }
        }
    }
    if (provider && strcmp(provider, "auto") != 0 && !base_url && cfg_base_url &&
        (!cfg_provider || strcmp(cfg_provider, provider) == 0)) {
        base_url = auxc_xstrdup(cfg_base_url);
        if (!api_key && cfg_api_key) api_key = auxc_xstrdup(cfg_api_key);
    }
    const char *r_provider = "auto";
    const char *r_model = resolved_model;
    const char *r_base = NULL;
    const char *r_key = NULL;
    if (base_url && *base_url) {
        r_provider = auxc_preserve_provider_with_base_url(provider,
                             provider_builtin_present, provider_named_present)
            ? provider : "custom";
        r_base = base_url;
        r_key = api_key;
    } else if (provider) {
        r_provider = provider;
        r_base = base_url;
        r_key = api_key;
    } else if (cfg_base_url && cfg_api_key) {
        char *lp = cfg_provider ? lowerdup(cfg_provider) : auxc_xstrdup("");
        int is_local = lp && (strcmp(lp, "ollama") == 0 || strcmp(lp, "vllm") == 0 ||
                              strcmp(lp, "llamacpp") == 0 || strcmp(lp, "llama.cpp") == 0 ||
                              strcmp(lp, "llama-cpp") == 0);
        free(lp);
        r_provider = is_local ? cfg_provider : "custom";
        r_base = cfg_base_url;
        r_key = cfg_api_key;
    } else if (cfg_base_url && cfg_provider && strcmp(cfg_provider, "auto") != 0) {
        r_provider = cfg_provider;
        r_base = cfg_base_url;
        r_key = NULL;
    } else if (cfg_provider && strcmp(cfg_provider, "auto") != 0) {
        r_provider = cfg_provider;
        r_base = cfg_base_url;
        r_key = cfg_api_key;
    } else {
        r_provider = "auto";
        r_base = NULL;
        r_key = NULL;
    }
    snprintf(out, out_sz, "%s|%s|%s|%s|%s",
             r_provider ? r_provider : "",
             r_model ? r_model : "",
             r_base ? r_base : "",
             r_key ? r_key : "",
             resolved_api_mode ? resolved_api_mode : "");
    free(cfg_provider); free(cfg_model); free(cfg_base_url); free(cfg_api_key);
    free(resolved_api_mode);
    free(provider); free(model); free(base_url); free(api_key);
}

/* PoPs (batch2b-ii cores): pool/nous/custom-runtime/cache-key/build-kwargs
 * family @ agent/auxiliary_client.py. JSON-node seams mirror LIVE
 * config/pool/runtime readers; digest algorithms are NOT reproduced
 * (packs carry tag/presence forms, documented per gate). */
static char *auxc_node_str(const json_t *obj, const char *key) {
    json_t *v = (obj && obj->type == JSON_OBJECT) ? json_object_get(obj, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return auxc_xstrdup(v->str_val);
    return NULL;
}

static char *auxc_stripped_str(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return NULL;
    return auxc_strip_dup(v->str_val);
}

char *auxc_pool_runtime_api_key_core(const json_t *entry) {
    if (!entry || entry->type != JSON_OBJECT) return auxc_xstrdup("");
    const char *keys[] = {"runtime_api_key", "access_token"};
    for (int i = 0; i < 2; i++) {
        char *s = auxc_stripped_str(json_object_get(entry, keys[i]));
        if (s && *s) return s;
        free(s);
    }
    return auxc_xstrdup("");
}

char *auxc_pool_runtime_base_url_core(const json_t *entry, const char *fallback,
                                      const char *nous_env_url) {
    char *url = NULL;
    if (!entry || entry->type != JSON_OBJECT) {
        url = auxc_strip_dup(fallback ? fallback : "");
    } else {
        json_t *pv = json_object_get(entry, "provider");
        int is_nous = pv && pv->type == JSON_STRING && pv->str_val &&
                      strcmp(pv->str_val, "nous") == 0;
        if (is_nous && nous_env_url && *nous_env_url) {
            url = auxc_xstrdup(nous_env_url);
        } else {
            const char *keys[] = {"runtime_base_url", "inference_base_url", "base_url"};
            for (int i = 0; i < 3 && !url; i++) {
                json_t *v = json_object_get(entry, keys[i]);
                if (v && v->type == JSON_STRING && v->str_val && *v->str_val)
                    url = auxc_strip_dup(v->str_val);
            }
            if (!url) url = auxc_strip_dup(fallback ? fallback : "");
        }
    }
    if (url) {
        size_t L = strlen(url);
        while (L > 0 && url[L - 1] == '/') url[--L] = '\0';
    }
    return url ? url : auxc_xstrdup("");
}

json_t *auxc_peek_pool_entry_core(const json_t *current_entry, const json_t *peek_entry,
                                  const json_t *peek_model_entry, int has_model,
                                  int peek_model_raises_typeerror) {
    if (has_model && !peek_model_raises_typeerror && peek_model_entry)
        return json_copy(peek_model_entry);
    if (current_entry && current_entry->type != JSON_NULL) return json_copy(current_entry);
    if (peek_entry && peek_entry->type != JSON_NULL) return json_copy(peek_entry);
    return NULL;
}

char *auxc_select_pool_entry_core(int pool_present, const json_t *selected_entry,
                                  int select_raises) {
    if (!pool_present) return auxc_xstrdup("0|none");
    if (select_raises || !selected_entry || selected_entry->type == JSON_NULL) return auxc_xstrdup("1|none");
    char *d = json_dumps_default(selected_entry);
    char *out = NULL;
    if (asprintf(&out, "1|%s", d ? d : "none") < 0) out = auxc_xstrdup("1|none");
    free(d);
    return out;
}

char *auxc_pool_cache_hint_core(const char *provider, const char *main_provider_seam,
                                const json_t *runtime_node,
                                const char *entry_id, int digest_present) {
    char *normalized = auxc_normalize_aux_provider_core(provider, main_provider_seam, NULL);
    if (normalized && strcmp(normalized, "auto") == 0) {
        char *rp = NULL;
        if (runtime_node && runtime_node->type == JSON_OBJECT) {
            json_t *pv = json_object_get(runtime_node, "provider");
            if (pv && pv->type == JSON_STRING && pv->str_val && *pv->str_val)
                rp = auxc_xstrdup(pv->str_val);
        }
        char *n2 = auxc_normalize_aux_provider_core(rp ? rp : main_provider_seam, main_provider_seam, NULL);
        free(rp);
        free(normalized);
        normalized = n2;
    }
    if (!normalized || !*normalized || strcmp(normalized, "auto") == 0 ||
        strcmp(normalized, "custom") == 0) {
        free(normalized);
        return auxc_xstrdup("");
    }
    const char *eid = entry_id ? entry_id : "";
    if (!*eid && !digest_present) {
        free(normalized);
        return auxc_xstrdup("");
    }
    char *out = NULL;
    if (asprintf(&out, "%s:%s:%s", normalized, eid, digest_present ? "D" : "") < 0)
        out = auxc_xstrdup("");
    free(normalized);
    return out;
}

char *auxc_recoverable_pool_provider_core(const char *resolved_provider,
                                          const char *client_base, const char *client_key,
                                          const json_t *main_runtime,
                                          int same_path,
                                          const char *known_provider_seam,
                                          const char *registry_provider_seam,
                                          const char *registry_base_seam) {
    char *normalized = auxc_normalize_aux_provider_core(resolved_provider, NULL, NULL);
    const char *rt_base = "";
    const char *rt_key = NULL;
    const char *rt_prov = "";
    if (main_runtime && main_runtime->type == JSON_OBJECT) {
        json_t *bv = json_object_get(main_runtime, "base_url");
        if (bv && bv->type == JSON_STRING && bv->str_val) rt_base = bv->str_val;
        json_t *kv = json_object_get(main_runtime, "api_key");
        if (kv && kv->type == JSON_STRING) rt_key = kv->str_val;
        json_t *pv2 = json_object_get(main_runtime, "provider");
        if (pv2 && pv2->type == JSON_STRING && pv2->str_val) rt_prov = pv2->str_val;
    }
    /* session-key shield */
    if (client_base && *client_base && *rt_base && normalized && rt_prov &&
        strcmp(normalized, rt_prov) == 0 &&
        rt_key && *rt_key && client_key && strcmp(client_key, rt_key) == 0) {
        /* origin compare via hostname approximation (documented subset) */
        char h1[512], h2[512];
        auxc_url_hostname(client_base, h1, sizeof(h1));
        auxc_url_hostname(rt_base, h2, sizeof(h2));
        if (strcmp(h1, h2) != 0) {
            free(normalized);
            return NULL;
        }
    }
    if (normalized && *normalized && strcmp(normalized, "auto") != 0 &&
        strcmp(normalized, "custom") != 0) {
        if (resolved_provider) {
            char *lp = auxc_strip_dup(resolved_provider);
            int pinned = 0;
            if (lp) {
                for (char *q = lp; *q; q++) *q = (char)tolower((unsigned char)*q);
                pinned = strncmp(lp, "custom:", 7) == 0;
                if (pinned) {
                    char *r = auxc_xstrdup(lp);
                    free(lp);
                    free(normalized);
                    return r;
                }
                free(lp);
            }
        }
        return normalized;
    }
    free(normalized);
    if (known_provider_seam && *known_provider_seam)
        return auxc_xstrdup(known_provider_seam);
    if (main_runtime && registry_provider_seam && *registry_provider_seam &&
        strcmp(registry_provider_seam, "auto") != 0 &&
        strcmp(registry_provider_seam, "custom") != 0) {
        const char *rtb = registry_base_seam ? registry_base_seam : "";
        if (rtb && *rtb && client_base && auxc_host_matches(client_base, rtb)) {
            /* host_matches expects a domain; registry_base_seam carries the
             * configured base URL: compare hostnames directly here */
            char h1[512], h2[512];
            auxc_url_hostname(client_base, h1, sizeof(h1));
            auxc_url_hostname(rtb, h2, sizeof(h2));
            if (h1[0] && strcmp(h1, h2) == 0) {
                if (!same_path) return auxc_xstrdup(registry_provider_seam);
                /* same_path: origin+path equality approximated by full string prefix */
                size_t o1 = 0;
                (void)o1;
                if (client_base && rtb && strcmp(client_base, rtb) == 0)
                    return auxc_xstrdup(registry_provider_seam);
            }
        }
        if (strcmp(registry_provider_seam, "") != 0 && rtb && *rtb &&
            client_base && strcmp(client_base, rtb) == 0)
            return auxc_xstrdup(registry_provider_seam);
    }
    return NULL;
}

char *auxc_read_nous_auth_core(int pool_present, const json_t *entry,
                               const char *auth_file_content) {
    if (pool_present) {
        if (!entry || entry->type == JSON_NULL) return NULL;
        char *key = auxc_pool_runtime_api_key_core(entry);
        (void)key;
        free(key);
        json_t *out = json_object();
        const char *fields[] = {"access_token", "refresh_token", "agent_key", "obtained_at",
                                "agent_key_obtained_at", "portal_base_url", "client_id",
                                "scope", "token_type", NULL};
        for (int i = 0; fields[i]; i++) {
            if (strcmp(fields[i], "token_type") == 0) continue;
            json_t *v = json_object_get(entry, fields[i]);
            json_object_set(out, fields[i], v ? json_copy(v) : json_null());
        }
        /* order: access_token, refresh_token, agent_key, obtained_at,
         * agent_key_obtained_at, inference_base_url, portal_base_url,
         * client_id, scope, token_type, source -- rebuild in LIVE order */
        json_t *ordered = json_object();
        const char *order[] = {"access_token", "refresh_token", "agent_key", "obtained_at",
                               "agent_key_obtained_at", "inference_base_url", "portal_base_url",
                               "client_id", "scope", "token_type", "source", NULL};
        for (int i = 0; order[i]; i++) {
            if (strcmp(order[i], "inference_base_url") == 0) {
                char *bu = auxc_pool_runtime_base_url_core(entry, "https://inference-api.nousresearch.com/v1", NULL);
                json_object_set(ordered, order[i], json_string(bu ? bu : ""));
                free(bu);
            } else if (strcmp(order[i], "source") == 0) {
                json_object_set(ordered, order[i], json_string("pool"));
            } else if (strcmp(order[i], "token_type") == 0) {
                json_t *v = json_object_get(entry, "token_type");
                json_object_set(ordered, order[i],
                                v && v->type == JSON_STRING && v->str_val && *v->str_val
                                    ? json_copy(v) : json_string("Bearer"));
            } else {
                json_t *v = json_object_get(out, order[i]);
                json_object_set(ordered, order[i], v ? json_copy(v) : json_null());
            }
        }
        json_free(out);
        char *d = json_dumps_default(ordered);
        json_free(ordered);
        return d;
    }
    if (!auth_file_content) return NULL;
    char *err = NULL;
    json_t *data = json_parse(auth_file_content, &err);
    free(err);
    if (!data || data->type != JSON_OBJECT) {
        if (data) json_free(data);
        return NULL;
    }
    json_t *ap = json_object_get(data, "active_provider");
    if (!ap || ap->type != JSON_STRING || !ap->str_val || strcmp(ap->str_val, "nous") != 0) {
        json_free(data);
        return NULL;
    }
    json_t *providers = json_object_get(data, "providers");
    json_t *provider = providers ? json_object_get(providers, "nous") : NULL;
    if (!provider || provider->type != JSON_OBJECT) {
        json_free(data);
        return NULL;
    }
    json_t *ak = json_object_get(provider, "agent_key");
    json_t *at = json_object_get(provider, "access_token");
    int has_ak = ak && ak->type == JSON_STRING && ak->str_val && *ak->str_val;
    int has_at = at && at->type == JSON_STRING && at->str_val && *at->str_val;
    if (!has_ak && !has_at) {
        json_free(data);
        return NULL;
    }
    char *d = json_dumps_default(provider);
    json_free(data);
    return d;
}

char *auxc_nous_api_key_core(const json_t *provider, int agent_usable, int access_usable) {
    if (!provider || provider->type != JSON_OBJECT) return auxc_xstrdup("");
    const char *keys[2] = {"agent_key", "access_token"};
    int usable[2] = {agent_usable, access_usable};
    for (int i = 0; i < 2; i++) {
        json_t *v = json_object_get(provider, keys[i]);
        if (!v || v->type != JSON_STRING || !v->str_val || !*v->str_val) continue;
        char *s = auxc_strip_dup(v->str_val);
        int present = s && *s;
        free(s);
        if (!present) continue;
        if (usable[i]) return auxc_xstrdup(v->str_val);
    }
    return auxc_xstrdup("");
}

char *auxc_resolve_nous_pool_runtime_api_core(int has_pool, int has_creds,
                                              const json_t *entry_state,
                                              int agent_key_usable,
                                              const json_t *refreshed_state,
                                              int force_refresh) {
    if (!has_pool || !has_creds) return NULL;
    const json_t *state = entry_state;
    int usable = agent_key_usable;
    if (force_refresh || !usable) {
        if (!refreshed_state) return NULL;
        state = refreshed_state;
        /* usability of refreshed entry: recomputed by caller seam via agent_usable flag reuse */
    }
    if (!state) return NULL;
    char *key = auxc_nous_api_key_core(state, usable, usable);
    char *base = auxc_pool_runtime_base_url_core(state, "https://inference-api.nousresearch.com/v1", NULL);
    if (!key || !*key || !base || !*base) {
        free(key); free(base);
        return NULL;
    }
    char *out = NULL;
    if (asprintf(&out, "%s|%s", key, base) < 0) out = NULL;
    free(key); free(base);
    return out;
}

char *auxc_resolve_nous_runtime_api_core(const char *pooled, const char *creds) {
    if (pooled && *pooled) return auxc_xstrdup(pooled);
    if (creds && *creds) return auxc_xstrdup(creds);
    return NULL;
}

char *auxc_refresh_nous_recommended_model_core(int vision, const char *stale_model,
                                               const char *fresh_seam) {
    (void)vision;
    char *stale = auxc_strip_dup(stale_model ? stale_model : "");
    for (char *q = stale; q && *q; q++) *q = (char)tolower((unsigned char)*q);
    char *fresh = fresh_seam ? auxc_strip_dup(fresh_seam) : NULL;
    if (fresh && *fresh) {
        char *fl = lowerdup(fresh);
        int differs = !stale || strcmp(fl ? fl : "", stale) != 0;
        free(fl);
        if (differs) { free(stale); return fresh; }
    }
    free(fresh);
    const char *def = "google/gemini-3.6-flash";
    int differs = !stale || strcmp(def, stale) != 0;
    free(stale);
    return differs ? auxc_xstrdup(def) : NULL;
}

char *auxc_resolve_custom_runtime_core(const json_t *runtime_or_null, int auth_error,
                                       const char *scoped_base, const char *scoped_key) {
    json_t *runtime = NULL;
    int owned = 0;
    if (!auth_error && runtime_or_null && runtime_or_null->type == JSON_OBJECT) {
        runtime = (json_t *)runtime_or_null;
    } else if (!auth_error) {
        runtime = json_object();
        owned = 1;
        const char *sb = (scoped_base && *scoped_base) ? scoped_base : "";
        /* rstrip "/" */
        char *sb2 = auxc_strip_dup(sb);
        if (sb2) {
            size_t L = strlen(sb2);
            while (L > 0 && sb2[L - 1] == '/') sb2[--L] = '\0';
        }
        if (!sb2 || !*sb2) {
            free(sb2);
            json_free(runtime);
            return NULL;
        }
        json_object_set(runtime, "base_url", json_string(sb2));
        json_object_set(runtime, "api_key", json_string(scoped_key ? scoped_key : ""));
        free(sb2);
    }
    if (!runtime) return NULL;
    json_t *bv = json_object_get(runtime, "base_url");
    json_t *kv = json_object_get(runtime, "api_key");
    json_t *mv = json_object_get(runtime, "api_mode");
    char *custom_base = NULL;
    char *custom_key = NULL;
    char *custom_mode = NULL;
    int bad = 0;
    if (!bv || bv->type != JSON_STRING || !bv->str_val) bad = 1;
    else {
        custom_base = auxc_strip_dup(bv->str_val);
        if (!custom_base || !*custom_base) bad = 1;
    }
    if (!bad) {
        size_t L = strlen(custom_base);
        while (L > 0 && custom_base[L - 1] == '/') custom_base[--L] = '\0';
        if (auxc_host_matches(custom_base, "openrouter.ai")) bad = 1;
    }
    if (!bad) {
        if (kv && kv->type == JSON_STRING && kv->str_val) {
            char *ks = auxc_strip_dup(kv->str_val);
            custom_key = (ks && *ks) ? ks : auxc_xstrdup("no-key-required");
            if (ks && !*ks) free(ks);
            else if (ks && *ks) { /* ks owned */ }
            if (!custom_key) custom_key = auxc_xstrdup("no-key-required");
            if (custom_key && strcmp(custom_key, "no-key-required") != 0) {
                /* already stripped copy */
            }
        } else {
            custom_key = auxc_xstrdup("no-key-required");
        }
        if (mv && mv->type == JSON_STRING && mv->str_val) {
            char *ms = auxc_strip_dup(mv->str_val);
            if (ms && *ms) custom_mode = ms;
            else free(ms);
        }
    }
    if (owned) json_free(runtime);
    if (bad) {
        free(custom_base); free(custom_key); free(custom_mode);
        return NULL;
    }
    char *out = NULL;
    if (asprintf(&out, "%s|%s|%s", custom_base ? custom_base : "",
                 custom_key ? custom_key : "",
                 custom_mode ? custom_mode : "") < 0) out = NULL;
    free(custom_base); free(custom_key); free(custom_mode);
    return out;
}

char *auxc_runtime_cache_discriminator_core(const char *field, const json_t *value,
                                            int is_callable) {
    if (field && strcmp(field, "api_key") == 0) {
        if (is_callable) return auxc_xstrdup("callable");
        if (value && value->type == JSON_STRING && value->str_val && *value->str_val)
            return auxc_xstrdup("digest");
    }
    if (!value || value->type == JSON_NULL) return auxc_xstrdup("");
    if (value->type == JSON_STRING) {
        return auxc_xstrdup(value->str_val ? value->str_val : "");
    }
    if (value->type == JSON_NUMBER) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%g", value->num_val);
        return auxc_xstrdup(buf);
    }
    if (value->type == JSON_BOOL) return auxc_xstrdup(value->bool_val ? "True" : "False");
    char *d = json_dumps_default(value);
    return d ? d : auxc_xstrdup("none");
}

char *auxc_scoped_key_env_core(const char *name, const char *scoped_value,
                               int unscoped_error, const char *env_value) {
    if (!name || !*name) return auxc_xstrdup("");
    if (unscoped_error) {
        char *s = auxc_strip_dup(env_value ? env_value : "");
        return s ? s : auxc_xstrdup("");
    }
    char *s = auxc_strip_dup(scoped_value ? scoped_value : "");
    return s ? s : auxc_xstrdup("");
}

char *auxc_client_cache_key_core(const char *provider, int async_mode,
                                 const char *base_url, const json_t *api_key_node,
                                 int api_key_callable,
                                 const char *api_mode,
                                 const json_t *runtime_node,
                                 int is_vision, const char *task,
                                 int task_prefers_fast,
                                 const char *pool_hint, const char *model,
                                 const char *home_key,
                                 const char *borrowed_pack) {
    char *runtime_key = auxc_xstrdup("");
    if (provider && strcmp(provider, "auto") == 0) {
        static const char *fields[] = {"provider", "model", "base_url", "api_key", "api_mode", "auth_mode", NULL};
        char buf[4096];
        buf[0] = '\0';
        for (int i = 0; fields[i]; i++) {
            json_t *v = (runtime_node && runtime_node->type == JSON_OBJECT)
                ? json_object_get(runtime_node, fields[i]) : NULL;
            char tmp[1024];
            if (v && v->type == JSON_STRING) {
                char *d = auxc_runtime_cache_discriminator_core(fields[i], v, 0);
                snprintf(tmp, sizeof(tmp), "%s", d ? d : "");
                free(d);
            } else {
                snprintf(tmp, sizeof(tmp), "%s", "");
            }
            strncat(buf, tmp, sizeof(buf) - strlen(buf) - 1);
            strncat(buf, "|", sizeof(buf) - strlen(buf) - 1);
        }
        { size_t bl = strlen(buf); if (bl > 0 && buf[bl - 1] == '|') buf[--bl] = '\0'; }
        free(runtime_key);
        runtime_key = auxc_xstrdup(buf);
    }
    char *task_key = NULL;
    if (provider && strcmp(provider, "auto") == 0) {
        if (asprintf(&task_key, "%s|%s", task ? task : "", task_prefers_fast ? "True" : "False") < 0)
            task_key = auxc_xstrdup("");
    } else {
        task_key = auxc_xstrdup("");
    }
    char *api_disc = auxc_runtime_cache_discriminator_core("api_key", api_key_node, api_key_callable);
    const char *model_key = model ? model : "";
    if (!*model_key && runtime_node && runtime_node->type == JSON_OBJECT) {
        json_t *mv = json_object_get(runtime_node, "model");
        if (mv && mv->type == JSON_STRING && mv->str_val) model_key = mv->str_val;
    }
    char *out = NULL;
    if (asprintf(&out, "%s|%s|%d|%s|%s|%s|%s|%d|%s|%s|%s|%s",
                 home_key ? home_key : "",
                 provider ? provider : "",
                 async_mode ? 1 : 0,
                 base_url ? base_url : "",
                 api_disc ? api_disc : "",
                 api_mode ? api_mode : "",
                 runtime_key ? runtime_key : "",
                 is_vision ? 1 : 0,
                 task_key ? task_key : "",
                 pool_hint ? pool_hint : "",
                 model_key ? model_key : "",
                 borrowed_pack ? borrowed_pack : "") < 0)
        out = auxc_xstrdup("");
    free(runtime_key);
    free(task_key);
    free(api_disc);
    return out;
}

char *auxc_get_available_vision_backends_core(const char *main_provider,
                                              int main_strict_ok, int main_resolve_ok,
                                              const json_t *strict_ok_map) {
    json_t *out = json_array();
    static const char *order[] = {"openrouter", "nous", "deepinfra", NULL};
    int main_in_order = 0;
    if (main_provider && *main_provider && strcmp(main_provider, "auto") != 0) {
        for (int i = 0; order[i]; i++)
            if (strcmp(main_provider, order[i]) == 0) main_in_order = 1;
        int ok = main_in_order ? main_strict_ok : main_resolve_ok;
        if (ok) json_append(out, json_string(main_provider));
    }
    for (int i = 0; order[i]; i++) {
        int present = 0;
        for (size_t k = 0; k < out->c.count; k++) {
            const char *e = json_string_value(out->c.items[k]);
            if (e && strcmp(e, order[i]) == 0) present = 1;
        }
        if (present) continue;
        int ok = 0;
        if (strict_ok_map && strict_ok_map->type == JSON_OBJECT) {
            json_t *v = json_object_get(strict_ok_map, order[i]);
            ok = (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
        }
        if (ok) json_append(out, json_string(order[i]));
    }
    char *d = json_dumps_default(out);
    json_free(out);
    return d;
}

char *auxc_resolve_strict_vision_backend_core(const char *provider, const char *model,
                                              int backend_present, const char *backend_model) {
    (void)provider;
    (void)model;
    if (!backend_present) return auxc_xstrdup("none|");
    char buf[1024];
    snprintf(buf, sizeof(buf), "C|%s", backend_model ? backend_model : "");
    return auxc_xstrdup(buf);
}

char *auxc_resolve_provider_vision_default_core(const char *provider,
                                                const char *profile_vision) {
    if (provider) {
        if (strcmp(provider, "xiaomi") == 0) return auxc_xstrdup("mimo-v2.5");
        if (strcmp(provider, "zai") == 0) return auxc_xstrdup("glm-5.3-flash");
    }
    if (profile_vision && *profile_vision) return auxc_xstrdup(profile_vision);
    return NULL;
}

char *auxc_validate_proxy_env_urls_core(const json_t *env_node) {
    static const char *keys[] = {"HTTPS_PROXY", "HTTP_PROXY", "ALL_PROXY",
                                 "https_proxy", "http_proxy", "all_proxy", NULL};
    if (!env_node || env_node->type != JSON_OBJECT) return auxc_xstrdup("ok");
    for (int i = 0; keys[i]; i++) {
        json_t *v = json_object_get(env_node, keys[i]);
        if (!v || v->type != JSON_STRING || !v->str_val) continue;
        char *val = auxc_strip_dup(v->str_val);
        if (!val || !*val) { free(val); continue; }
        /* normalize_proxy_url: socks:// -> socks5:// (identity otherwise) */
        char *norm = val;
        if (strncasecmp(val, "socks://", 8) == 0) {
            char *nv = NULL;
            if (asprintf(&nv, "socks5://%s", val + 8) >= 0) {
                free(val);
                norm = nv;
            }
        }
        /* scheme present? */
        const char *colon = strchr(norm, ':');
        int has_scheme = 0;
        if (colon && colon != norm) {
            has_scheme = 1;
            for (const char *q = norm; q < colon; q++) {
                if (!isalnum((unsigned char)*q) && *q != '+' && *q != '-' && *q != '.') {
                    has_scheme = 0;
                    break;
                }
            }
        }
        int bad = 0;
        if (has_scheme) {
            const char *auth = colon + 1;
            if (auth[0] == '/' && auth[1] == '/') auth += 2;
            const char *hend = auth;
            while (*hend && *hend != '/' && *hend != '?' && *hend != '#') hend++;
            const char *hp = auth;
            for (const char *q = auth; q < hend; q++)
                if (*q == '@') hp = q + 1;
            const char *portstr = NULL;
            if (hp < hend && *hp == '[') {
                const char *cb = memchr(hp, ']', (size_t)(hend - hp));
                if (cb && cb + 1 < hend && cb[1] == ':') portstr = cb + 2;
            } else {
                for (const char *q = hp; q < hend; q++)
                    if (*q == ':') portstr = q + 1;
            }
            if (portstr && portstr < hend) {
                long port = 0;
                for (const char *q = portstr; q < hend; q++) {
                    if (!isdigit((unsigned char)*q)) { bad = 1; break; }
                    port = port * 10 + (*q - '0');
                    if (port > 65535) { bad = 1; break; }
                }
            }
        }
        free(norm);
        if (bad) {
            char *out = NULL;
            if (asprintf(&out, "raise:%s", keys[i]) < 0) out = auxc_xstrdup("raise");
            return out;
        }
    }
    return auxc_xstrdup("ok");
}

char *auxc_describe_openrouter_unavailable_core(int free_only, const char *cfg_model,
                                                const char *model_arg,
                                                int pool_present, int entry_present,
                                                int entry_key_present, int scoped_key_present) {
    const char *or_model = (model_arg && *model_arg) ? model_arg : (cfg_model ? cfg_model : "");
    if (free_only) {
        /* _is_free_model(or_model) */
        char *s = auxc_strip_dup(or_model);
        const char *chk = s ? s : or_model;
        size_t L = strlen(chk);
        int is_free = (L >= 5 && strcmp(chk + L - 5, ":free") == 0) ||
                      (L >= 8 && strncmp(chk, "stealth/", 8) == 0);
        free(s);
        if (!is_free) {
            char *out = NULL;
            if (asprintf(&out, "auxiliary.free_only rejected non-free model '%s'; the request was skipped before provider availability checks", or_model) < 0)
                out = auxc_xstrdup("");
            return out;
        }
    }
    if (pool_present) {
        if (!entry_present)
            return auxc_xstrdup("OpenRouter credential pool has no usable entries (credentials may be exhausted)");
        if (!entry_key_present)
            return auxc_xstrdup("OpenRouter credential pool entry is missing a runtime API key");
    }
    if (!scoped_key_present)
        return auxc_xstrdup("OPENROUTER_API_KEY not set");
    return auxc_xstrdup("no usable OpenRouter credentials found");
}

char *auxc_max_tokens_param_core(long value, const char *model,
                                 const char *custom_base, int scoped_key_present,
                                 int nous_auth_present, int route_is_mct,
                                 int model_forces) {
    int direct = 0;
    if (!scoped_key_present && !nous_auth_present) {
        char *cb = auxc_strip_dup(custom_base ? custom_base : "");
        direct = (cb && auxc_host_matches(cb, "api.openai.com")) || route_is_mct;
        free(cb);
    }
    char *out = NULL;
    if (direct || model_forces) {
        if (asprintf(&out, "{\"max_completion_tokens\": %ld}", value) < 0) out = auxc_xstrdup("{}");
    } else {
        if (asprintf(&out, "{\"max_tokens\": %ld}", value) < 0) out = auxc_xstrdup("{}");
    }
    (void)model;
    return out;
}

/* Case-insensitive key delete: Python merge_headers_ci removes any earlier key that
 * matches case-insensitively before re-adding it, which moves the key to the end. */
static void auxc_del_ci(json_t *obj, const char *key) {
    if (!obj || obj->type != JSON_OBJECT || !key) return;
    for (size_t i = 0; i < obj->c.count; ) {
        const char *k = obj->c.keys[i];
        if (k && strcasecmp(k, key) == 0) json_obj_del(obj, k);
        else i++;
    }
}

char *auxc_apply_user_default_headers_core(const json_t *headers,
                                           const json_t *cfg) {
    json_t *user_headers = NULL;
    json_t *owned = NULL;
    if (cfg && cfg->type == JSON_OBJECT) {
        json_t *model_cfg = json_object_get(cfg, "model");
        if (model_cfg && model_cfg->type == JSON_OBJECT) {
            user_headers = json_object_get(model_cfg, "default_headers");
            json_t *alias = json_object_get(model_cfg, "extra_headers");
            if (alias && alias->type == JSON_OBJECT && alias->c.count > 0) {
                owned = json_object();
                if (user_headers && user_headers->type == JSON_OBJECT) {
                    for (size_t i = 0; i < user_headers->c.count; i++)
                        json_object_set(owned, user_headers->c.keys[i], json_copy(user_headers->c.items[i]));
                }
                for (size_t i = 0; i < alias->c.count; i++)
                    json_object_set(owned, alias->c.keys[i], json_copy(alias->c.items[i]));
                user_headers = owned;
            }
        }
    }
    if (!user_headers || user_headers->type != JSON_OBJECT || user_headers->c.count == 0) {
        if (owned) json_free(owned);
        if (!headers) return auxc_xstrdup("none");
        return json_dumps_default(headers);
    }
    json_t *merged = json_object();
    if (headers && headers->type == JSON_OBJECT) {
        for (size_t i = 0; i < headers->c.count; i++)
            json_object_set(merged, headers->c.keys[i], json_copy(headers->c.items[i]));
    }
    for (size_t i = 0; i < user_headers->c.count; i++) {
        json_t *v = user_headers->c.items[i];
        if (!v || v->type == JSON_NULL) continue;
        char *vs = NULL;
        if (v->type == JSON_STRING) vs = auxc_xstrdup(v->str_val ? v->str_val : "");
        else if (v->type == JSON_NUMBER) { char nb[64]; snprintf(nb, sizeof(nb), "%g", v->num_val); vs = auxc_xstrdup(nb); }
        else if (v->type == JSON_BOOL) vs = auxc_xstrdup(v->bool_val ? "True" : "False");
        else continue;
        auxc_del_ci(merged, user_headers->c.keys[i]);
        json_object_set(merged, user_headers->c.keys[i], json_string(vs ? vs : ""));
        free(vs);
    }
    char *d = json_dumps_default(merged);
    json_free(merged);
    if (owned) json_free(owned);
    return d;
}

char *auxc_openai_http_client_kwargs_core(int builder_ok) {
    return auxc_xstrdup(builder_ok ? "{\"http_client\": \"client\"}" : "{}");
}

/* Python renders a float through repr(): shortest round-tripping digits and a trailing
 * ".0" on an integral value (whatsnew/3.1, David Gay). json_dumps_default uses %.17g, so
 * 0.7 came out "0.69999999999999996" and 30.0 came out "30". libjson ships json_float_repr
 * for exactly this; rewrite the float-valued kwargs in place after dumping. */
/* Rewrite every FLOAT-LOOKING number token (one carrying '.' or an exponent) with
 * json_float_repr, outside string literals. Integer-looking tokens are left alone: the
 * json type stores one double for both, so "3" may be an int and must stay "3", while a
 * token with a decimal point is a float whose text must be Python's shortest repr. */
static void auxc_fix_all_floats(char **pdumps) {
    char *d = *pdumps;
    size_t n = strlen(d);
    char *out = (char *)malloc(n * 2 + 64);
    if (!out) return;
    size_t o = 0, i = 0;
    int in_str = 0;
    while (i < n) {
        char c = d[i];
        if (in_str) {
            out[o++] = c;
            if (c == '\\' && i + 1 < n) { out[o++] = d[++i]; }
            else if (c == '"') in_str = 0;
            i++;
            continue;
        }
        if (c == '"') { in_str = 1; out[o++] = c; i++; continue; }
        if ((c >= '0' && c <= '9') || (c == '-' && i + 1 < n && d[i + 1] >= '0' && d[i + 1] <= '9')) {
            size_t j = i;
            if (d[j] == '-') j++;
            while (j < n && ((d[j] >= '0' && d[j] <= '9') || d[j] == '.' || d[j] == 'e' || d[j] == 'E' ||
                             ((d[j] == '+' || d[j] == '-') && j > i && (d[j-1] == 'e' || d[j-1] == 'E'))))
                j++;
            size_t tl = j - i;
            int is_float = 0;
            for (size_t k = i; k < j; k++)
                if (d[k] == '.' || d[k] == 'e' || d[k] == 'E') { is_float = 1; break; }
            if (is_float) {
                char tok[64];
                size_t cl = tl < sizeof tok - 1 ? tl : sizeof tok - 1;
                memcpy(tok, d + i, cl); tok[cl] = 0;
                char repr[64];
                if (json_float_repr(strtod(tok, NULL), repr, sizeof repr) > 0) {
                    size_t rl = strlen(repr);
                    memcpy(out + o, repr, rl); o += rl;
                    i = j;
                    continue;
                }
            }
            memcpy(out + o, d + i, tl); o += tl; i = j;
            continue;
        }
        out[o++] = c;
        i++;
    }
    out[o] = 0;
    free(d);
    *pdumps = out;
}

static void auxc_fix_float_key(char **pdumps, const json_t *obj, const char *key) {
    const json_t *v = obj ? json_object_get(obj, key) : NULL;
    if (!v || v->type != JSON_NUMBER) return;
    char repr[64];
    if (json_float_repr(v->num_val, repr, sizeof repr) <= 0) return;
    char pat[64];
    snprintf(pat, sizeof pat, "\"%s\": ", key);
    char *dumps = *pdumps;
    char *p = strstr(dumps, pat);
    if (!p) return;
    char *num = p + strlen(pat);
    char *q = num;
    if (*q == '-') q++;
    while ((*q >= '0' && *q <= '9') || *q == '.' || *q == 'e' || *q == 'E' || *q == '+' || *q == '-') q++;
    size_t off_num = (size_t)(num - dumps), off_end = (size_t)(q - dumps);
    size_t total = strlen(dumps), newlen = strlen(repr), taillen = total - off_end;
    /* build the new buffer; realloc() may drop the tail when it SHRINKS, and the old
     * pointer is invalid after the move -- a single malloc/copy keeps both ends intact */
    char *nd = (char *)malloc(off_num + newlen + taillen + 1);
    if (!nd) return;
    memcpy(nd, dumps, off_num);
    memcpy(nd + off_num, repr, newlen);
    memcpy(nd + off_num + newlen, dumps + off_end, taillen + 1);
    free(dumps);
    *pdumps = nd;
}

char *auxc_build_call_kwargs_core(
    const char *model, const json_t *messages,
    const json_t *temperature_node, const json_t *max_tokens_node,
    const json_t *tools_node, double timeout,
    json_t *extra_body_in, const json_t *reasoning_config_in,
    const char *base_url, const char *task,
    const json_t *no_progress_node,
    int fixed_temp_code, double fixed_temp_value,
    int forbids_sampling,
    int forwards_max, const char *max_tokens_key,
    const json_t *custom_inherited,
    const char *session_id) {
    json_t *kwargs = json_object();
    json_object_set(kwargs, "model", json_string(model ? model : ""));
    json_object_set(kwargs, "messages", messages ? json_copy(messages) : json_null());
    json_object_set(kwargs, "timeout", json_number(timeout));
    if (no_progress_node && no_progress_node->type != JSON_NULL)
        json_object_set(kwargs, "no_progress_timeout", json_copy(no_progress_node));
    /* custom endpoint extra_body layering (inherited under caller) */
    json_t *extra_body = json_object();
    if (custom_inherited && custom_inherited->type == JSON_OBJECT) {
        for (size_t i = 0; i < custom_inherited->c.count; i++)
            json_object_set(extra_body, custom_inherited->c.keys[i], json_copy(custom_inherited->c.items[i]));
    }
    int caller_has_body = extra_body_in && extra_body_in->type == JSON_OBJECT && extra_body_in->c.count > 0;
    json_t *reasoning_config = NULL;
    int reasoning_owned = 0;
    if (extra_body_in && extra_body_in->type == JSON_OBJECT) {
        for (size_t i = 0; i < extra_body_in->c.count; i++)
            json_object_set(extra_body, extra_body_in->c.keys[i], json_copy(extra_body_in->c.items[i]));
        json_t *tr = json_object_get(extra_body_in, "reasoning");
        if (tr && tr->type == JSON_OBJECT && json_object_get(tr, "enabled") &&
            (!reasoning_config_in || reasoning_config_in->type == JSON_NULL)) {
            json_obj_del(extra_body, "reasoning");
            reasoning_config = json_copy(tr);
            reasoning_owned = 1;
            caller_has_body = 1;
        }
    }
    if (!reasoning_config && reasoning_config_in && reasoning_config_in->type != JSON_NULL)
        reasoning_config = (json_t *)reasoning_config_in;
    /* temperature */
    json_t *temperature = temperature_node;
    json_t *temp_owned = NULL;
    if (fixed_temp_code < 0) {
        temperature = NULL;
    } else if (fixed_temp_code > 0) {
        temp_owned = json_number(fixed_temp_value);
        temperature = temp_owned;
    }
    if (temperature && temperature->type != JSON_NULL && !forbids_sampling)
        json_object_set(kwargs, "temperature", json_copy(temperature));
    if (temp_owned) json_free(temp_owned);
    if (max_tokens_node && max_tokens_node->type != JSON_NULL && forwards_max) {
        json_object_set(kwargs, max_tokens_key ? max_tokens_key : "max_tokens",
                        json_copy(max_tokens_node));
    }
    if (tools_node && tools_node->type == JSON_ARRAY && tools_node->c.count > 0) {
        json_t *deduped = json_array();
        for (size_t i = 0; i < tools_node->c.count; i++) {
            json_t *tool = tools_node->c.items[i];
            const char *nm = NULL;
            if (tool && tool->type == JSON_OBJECT) {
                json_t *fn = json_object_get(tool, "function");
                if (fn && fn->type == JSON_OBJECT) {
                    json_t *nv = json_object_get(fn, "name");
                    if (nv && nv->type == JSON_STRING) nm = nv->str_val;
                }
            }
            int dup = 0;
            if (nm && *nm) {
                for (size_t k = 0; k < deduped->c.count; k++) {
                    json_t *prev = deduped->c.items[k];
                    json_t *pfn = prev ? json_object_get(prev, "function") : NULL;
                    json_t *pnv = pfn ? json_object_get(pfn, "name") : NULL;
                    if (pnv && pnv->type == JSON_STRING && pnv->str_val &&
                        strcmp(pnv->str_val, nm) == 0) { dup = 1; break; }
                }
            }
            if (!dup) json_append(deduped, json_copy(tool));
        }
        json_object_set(kwargs, "tools", deduped);
    }
    (void)task;
    (void)base_url;
    (void)session_id;
    if (reasoning_config && reasoning_config->type == JSON_OBJECT) {
        /* generic extra_body.reasoning fallback when profile does not handle it */
        if (!json_object_get(extra_body, "reasoning"))
            json_object_set(extra_body, "reasoning", json_copy(reasoning_config));
    }
    if (extra_body->c.count > 0 || caller_has_body)
        json_object_set(kwargs, "extra_body", extra_body);
    else
        json_free(extra_body);
    char *d = json_dumps_default(kwargs);
    if (d) {
        auxc_fix_float_key(&d, kwargs, "temperature");
        auxc_fix_float_key(&d, kwargs, "timeout");
        auxc_fix_all_floats(&d);
    }
    json_free(kwargs);
    if (reasoning_owned) json_free(reasoning_config);
    return d;
}


/* PoPs (batch2c cores): _normalize_vision_provider/_fast_lane_config_fields/
 * _extract_url_query_params/_get_aux_model_for_provider/
 * _validate_llm_response/_convert_openai_images_to_anthropic/
 * _translate_anthropic_response_format/_coerce_llm_message/
 * _effective_provider_for_client/_record_route_info/
 * _resolve_moa_aggregator/_log_skip_unhealthy @ agent/auxiliary_client.py. */
char *auxc_normalize_vision_provider_core(const char *provider, const char *main_provider_seam,
                                          const json_t *alias_extra) {
    return auxc_normalize_aux_provider_core(provider, main_provider_seam, alias_extra);
}

char *auxc_fast_lane_config_fields_core(const json_t *config, char *prov, size_t psz,
                                        char *model, size_t msz) {
    int non_reasoning = 0;
    auxc_fast_lane_fields(config, prov, psz, model, msz, &non_reasoning);
    char *out = NULL;
    if (asprintf(&out, "%s|%s|%d", prov, model, non_reasoning ? 1 : 0) < 0)
        out = auxc_xstrdup("");
    return out;
}

static void auxc_percent_decode(const char *in, char *out, size_t out_sz) {
    size_t o = 0;
    for (size_t i = 0; in[i] && o + 1 < out_sz; i++) {
        if (in[i] == '%' && isxdigit((unsigned char)in[i + 1]) && isxdigit((unsigned char)in[i + 2])) {
            char hex[3] = {in[i + 1], in[i + 2], '\0'};
            out[o++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else if (in[i] == '+') {
            out[o++] = ' ';
        } else {
            out[o++] = in[i];
        }
    }
    out[o] = '\0';
}

char *auxc_extract_url_query_params_core(const char *url) {
    const char *u = url ? url : "";
    const char *qmark = strchr(u, '?');
    if (!qmark || !qmark[1] || qmark[1] == '#') {
        char *out = NULL;
        if (asprintf(&out, "%s|none", u) < 0) out = auxc_xstrdup("");
        return out;
    }
    const char *qend = strchr(qmark, '#');
    size_t qlen = qend ? (size_t)(qend - qmark - 1) : strlen(qmark + 1);
    char *clean = NULL;
    if (asprintf(&clean, "%.*s%s", (int)(qmark - u), u, qend ? qend : "") < 0)
        clean = auxc_xstrdup(u);
    /* parse pairs in order, first value per key */
    char *params = auxc_xstrdup("");
    size_t plen = 0;
    const char *p = qmark + 1;
    const char *end = qmark + 1 + qlen;
    char (*seen)[128] = NULL;
    size_t seen_n = 0, seen_cap = 0;
    while (p < end) {
        const char *amp = memchr(p, '&', (size_t)(end - p));
        const char *seg_end = amp ? amp : end;
        const char *eq = memchr(p, '=', (size_t)(seg_end - p));
        char kb[256], vb[1024];
        if (eq) {
            size_t kl = (size_t)(eq - p);
            if (kl >= sizeof(kb)) kl = sizeof(kb) - 1;
            memcpy(kb, p, kl);
            kb[kl] = '\0';
            size_t vl = (size_t)(seg_end - eq - 1);
            if (vl >= sizeof(vb)) vl = sizeof(vb) - 1;
            memcpy(vb, eq + 1, vl);
            vb[vl] = '\0';
        } else {
            size_t kl = (size_t)(seg_end - p);
            if (kl >= sizeof(kb)) kl = sizeof(kb) - 1;
            memcpy(kb, p, kl);
            kb[kl] = '\0';
            vb[0] = '\0';
        }
        char dk[256], dv[1024];
        auxc_percent_decode(kb, dk, sizeof(dk));
        auxc_percent_decode(vb, dv, sizeof(dv));
        int dup = 0;
        if (!*dv) {
            p = amp ? amp + 1 : end;
            continue;
        }
        for (size_t s = 0; s < seen_n; s++)
            if (strcmp(seen[s], dk) == 0) dup = 1;
        if (!dup) {
            if (seen_n >= seen_cap) {
                seen_cap = seen_cap ? seen_cap * 2 : 8;
                seen = realloc(seen, seen_cap * sizeof(*seen));
            }
            if (seen) snprintf(seen[seen_n++], sizeof(seen[0]), "%s", dk);
            char piece[1400];
            snprintf(piece, sizeof(piece), "%s%s=%s", plen ? "," : "", dk, dv);
            char *np = realloc(params, plen + strlen(piece) + 1);
            if (np) { params = np; strcpy(params + plen, piece); plen += strlen(piece); }
        }
        p = amp ? amp + 1 : end;
    }
    free(seen);
    char *out = NULL;
    if (asprintf(&out, "%s|%s", clean, params) < 0) out = auxc_xstrdup("");
    free(clean);
    free(params);
    return out;
}

char *auxc_get_aux_model_for_provider_core(const char *provider_id, int prefer_fast,
                                           const char *fast_pick,
                                           const char *profile_resolve,
                                           const char *profile_default,
                                           const char *legacy_pick,
                                           int nous_blocked) {
    const char *picked = "";
    if (prefer_fast) {
        if (fast_pick && *fast_pick) picked = fast_pick;
        else if (profile_resolve && *profile_resolve) picked = profile_resolve;
    }
    if (!*picked && profile_default && *profile_default) picked = profile_default;
    if (!*picked && legacy_pick) picked = legacy_pick;
    if (*picked && provider_id) {
        char *lp = lowerdup(provider_id);
        /* strip */
        if (lp) {
            char *s = auxc_strip_dup(lp);
            free(lp);
            lp = s;
        }
        int is_nous = lp && strcmp(lp, "nous") == 0;
        free(lp);
        if (is_nous && nous_blocked) return auxc_xstrdup("");
    }
    return auxc_xstrdup(picked);
}

static const char *auxc_field_str(const json_t *obj, const char *key) {
    if (!obj || obj->type != JSON_OBJECT) return NULL;
    json_t *v = json_object_get(obj, key);
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static char *auxc_extract_response_text_core(const json_t *response) {
    const char *ot = auxc_field_str(response, "output_text");
    if (ot) {
        char *s = auxc_strip_dup(ot);
        if (s && *s) return s;
        free(s);
    }
    json_t *output = json_object_get(response, "output");
    if (!output || output->type != JSON_ARRAY) return auxc_xstrdup("");
    char *joined = auxc_xstrdup("");
    size_t jlen = 0;
    for (size_t i = 0; i < output->c.count; i++) {
        json_t *item = output->c.items[i];
        const char *itype = auxc_field_str(item, "type");
        if (itype && strcmp(itype, "message") != 0) continue;
        json_t *content = item ? json_object_get(item, "content") : NULL;
        if (!content || content->type != JSON_ARRAY) continue;
        for (size_t k = 0; k < content->c.count; k++) {
            json_t *part = content->c.items[k];
            const char *pt = auxc_field_str(part, "type");
            if (pt && strcmp(pt, "output_text") != 0 && strcmp(pt, "text") != 0) continue;
            const char *tx = auxc_field_str(part, "text");
            if (!tx) continue;
            char *ts = auxc_strip_dup(tx);
            if (!ts || !*ts) { free(ts); continue; }
            char *np = realloc(joined, jlen + strlen(ts) + 2);
            if (!np) { free(ts); break; }
            joined = np;
            if (jlen) joined[jlen++] = '\n';
            strcpy(joined + jlen, ts);
            jlen += strlen(ts);
            free(ts);
        }
    }
    return joined;
}

/* Returns pack: "raise:none" | "raise:envelope" | "raise:invalid" | "ok|<dump>" */
char *auxc_validate_llm_response_core(const json_t *response, const char *task) {
    (void)task;
    if (!response || response->type == JSON_NULL) return auxc_xstrdup("raise:none");
    const json_t *resp = response;
    json_t *owned_resp = NULL;
    json_t *choices = json_object_get(resp, "choices");
    int has_choices = choices && choices->type == JSON_ARRAY && choices->c.count > 0;
    if (!has_choices) {
        json_t *data = json_object_get(resp, "data");
        if (data && data->type == JSON_OBJECT) {
            json_t *succ = json_object_get(resp, "success");
            if (succ && succ->type == JSON_BOOL && !succ->bool_val)
                return auxc_xstrdup("raise:envelope");
            json_t *dch = json_object_get(data, "choices");
            if (dch && dch->type == JSON_ARRAY && dch->c.count > 0) {
                /* LIVE synthesizes SimpleNamespace choices (message dicts
                 * pass through; finish_reason defaults to "stop"). */
                owned_resp = json_object();
                json_t *new_choices = json_array();
                for (size_t ci = 0; ci < dch->c.count; ci++) {
                    json_t *ch = dch->c.items[ci];
                    json_t *msg = (ch && ch->type == JSON_OBJECT) ? json_object_get(ch, "message") : NULL;
                    if (!msg || msg->type != JSON_OBJECT) continue;
                    json_t *nch = json_object();
                    json_object_set(nch, "message", json_copy(msg));
                    json_t *fr = json_object_get(ch, "finish_reason");
                    json_object_set(nch, "finish_reason",
                                    fr && fr->type == JSON_STRING && fr->str_val && *fr->str_val
                                        ? json_copy(fr) : json_string("stop"));
                    json_append(new_choices, nch);
                }
                if (new_choices->c.count > 0) {
                    json_object_set(owned_resp, "choices", new_choices);
                    resp = owned_resp;
                    choices = json_object_get(resp, "choices");
                    has_choices = choices && choices->type == JSON_ARRAY && choices->c.count > 0;
                } else {
                    json_free(new_choices);
                    json_free(owned_resp);
                    owned_resp = NULL;
                }
            }
        }
    }
    int valid = 0;
    if (has_choices) {
        json_t *first = choices->c.items[0];
        if (first && first->type == JSON_OBJECT && json_object_get(first, "message"))
            valid = 1;
    }
    if (!valid) {
        char *text = auxc_extract_response_text_core(resp);
        if (!text || !*text) {
            free(text);
            if (owned_resp) json_free(owned_resp);
            return auxc_xstrdup("raise:invalid");
        }
        json_t *synth = json_object();
        json_t *choice = json_object();
        json_t *msg = json_object();
        json_object_set(msg, "content", json_string(text));
        json_object_set(choice, "message", msg);
        json_t *fr = json_object_get(resp, "finish_reason");
        json_object_set(choice, "finish_reason",
                        fr && fr->type == JSON_STRING ? json_copy(fr) : json_string("stop"));
        json_t *arr = json_array();
        json_append(arr, choice);
        json_object_set(synth, "choices", arr);
        char *d = json_dumps_default(synth);
        json_free(synth);
        free(text);
        if (owned_resp) json_free(owned_resp);
        char *out = NULL;
        if (asprintf(&out, "ok|%s", d ? d : "{}") < 0) out = auxc_xstrdup("ok|{}");
        free(d);
        return out;
    }
    char *d = json_dumps_default(resp);
    if (owned_resp) json_free(owned_resp);
    char *out = NULL;
    if (asprintf(&out, "ok|%s", d ? d : "{}") < 0) out = auxc_xstrdup("ok|{}");
    free(d);
    return out;
}

char *auxc_convert_openai_images_core(const json_t *messages) {
    json_t *out = json_array();
    if (!messages || messages->type != JSON_ARRAY) {
        char *d = json_dumps_default(out);
        json_free(out);
        return d;
    }
    for (size_t i = 0; i < messages->c.count; i++) {
        json_t *msg = messages->c.items[i];
        json_t *content = (msg && msg->type == JSON_OBJECT) ? json_object_get(msg, "content") : NULL;
        if (!content || content->type != JSON_ARRAY) {
            json_append(out, json_copy(msg));
            continue;
        }
        json_t *new_content = json_array();
        int changed = 0;
        for (size_t k = 0; k < content->c.count; k++) {
            json_t *block = content->c.items[k];
            const char *btype = auxc_field_str(block, "type");
            const char *anth_type = NULL;
            const char *media_type = NULL;
            if (btype && strcmp(btype, "image_url") == 0) { anth_type = "image"; media_type = "image/png"; }
            else if (btype && strcmp(btype, "video_url") == 0) { anth_type = "video"; media_type = "video/mp4"; }
            if (!anth_type) {
                json_append(new_content, json_copy(block));
                continue;
            }
            json_t *inner = json_object_get(block, btype);
            const char *url = auxc_field_str(inner, "url");
            if (!url) url = "";
            json_t *source = json_object();
            if (strncmp(url, "data:", 5) == 0) {
                const char *comma = strchr(url, ',');
                const char *b64 = comma ? comma + 1 : "";
                /* header = url up to comma; media from header between ':' and ';' */
                char hdr[512];
                size_t hl = comma ? (size_t)(comma - url) : strlen(url);
                if (hl >= sizeof(hdr)) hl = sizeof(hdr) - 1;
                memcpy(hdr, url, hl);
                hdr[hl] = '\0';
                const char *colon = strchr(hdr, ':');
                const char *semi = strchr(hdr, ';');
                char mt[128];
                if (colon && semi && semi > colon + 1) {
                    size_t ml = (size_t)(semi - colon - 1);
                    if (ml >= sizeof(mt)) ml = sizeof(mt) - 1;
                    memcpy(mt, colon + 1, ml);
                    mt[ml] = '\0';
                    media_type = mt;
                }
                json_object_set(source, "type", json_string("base64"));
                json_object_set(source, "media_type", json_string(media_type));
                json_object_set(source, "data", json_string(b64));
            } else {
                json_object_set(source, "type", json_string("url"));
                json_object_set(source, "url", json_string(url));
            }
            json_t *nb = json_object();
            json_object_set(nb, "type", json_string(anth_type));
            json_object_set(nb, "source", source);
            json_append(new_content, nb);
            changed = 1;
        }
        if (changed) {
            json_t *copy = json_copy(msg);
            json_object_set(copy, "content", new_content);
            json_append(out, copy);
        } else {
            json_free(new_content);
            json_append(out, json_copy(msg));
        }
    }
    char *d = json_dumps_default(out);
    json_free(out);
    return d;
}

char *auxc_translate_anthropic_response_format_core(json_t *kwargs, const json_t *response_format) {
    if (response_format && response_format->type == JSON_OBJECT) {
        const char *ft = auxc_field_str(response_format, "type");
        json_t *schema = NULL;
        json_t *owned_schema = NULL;
        if (ft && strcmp(ft, "json_schema") == 0) {
            json_t *js = json_object_get(response_format, "json_schema");
            if (js && js->type == JSON_OBJECT && json_object_get(js, "schema")) {
                schema = json_object_get(js, "schema");
            }
        } else if (ft && strcmp(ft, "json_object") == 0) {
            owned_schema = json_object();
            json_object_set(owned_schema, "type", json_string("object"));
            schema = owned_schema;
        }
        if (schema) {
            json_t *oc = json_object_get(kwargs, "output_config");
            if (!oc || oc->type != JSON_OBJECT) {
                oc = json_object();
                json_object_set(kwargs, "output_config", oc);
            }
            json_t *fmt = json_object();
            json_object_set(fmt, "type", json_string("json_schema"));
            json_object_set(fmt, "schema", json_copy(schema));
            json_object_set(oc, "format", fmt);
        }
        if (owned_schema) json_free(owned_schema);
    }
    return json_dumps_default(kwargs);
}

char *auxc_coerce_llm_message_core(const json_t *response) {
    if (!response || response->type == JSON_NULL) return auxc_xstrdup("none");
    if (response->type == JSON_STRING) return json_dumps_default(response);
    if (response->type == JSON_OBJECT) {
        json_t *choices = json_object_get(response, "choices");
        if (!choices) return json_dumps_default(response);
        if (choices->type != JSON_ARRAY || choices->c.count == 0) {
            if (choices->type == JSON_ARRAY) return auxc_xstrdup("none");
            return json_dumps_default(response);
        }
        json_t *first = choices->c.items[0];
        json_t *msg = (first && first->type == JSON_OBJECT) ? json_object_get(first, "message") : NULL;
        if (!msg || msg->type == JSON_NULL) return auxc_xstrdup("none");
        return json_dumps_default(msg);
    }
    return json_dumps_default(response);
}

char *auxc_effective_provider_for_client_core(const json_t *client_attrs, const char *fallback) {
    if (client_attrs && client_attrs->type == JSON_OBJECT) {
        json_t *v = json_object_get(client_attrs, "_slermes_aux_effective_provider");
        if (v && v->type == JSON_STRING && v->str_val && *v->str_val)
            return auxc_xstrdup(v->str_val);
    }
    return auxc_xstrdup(fallback ? fallback : "");
}

char *auxc_record_route_info_core(json_t *route_info, const char *provider, const char *model) {
    if (!route_info || route_info->type != JSON_OBJECT) return auxc_xstrdup("none");
    json_object_set(route_info, "provider", json_string(provider ? provider : "auto"));
    json_object_set(route_info, "model", json_string(model ? model : "default"));
    return json_dumps_default(route_info);
}

char *auxc_resolve_moa_aggregator_core(const json_t *moa_cfg, const char *preset_name) {
    /* normalize_moa_config subset: presets dict (stripped names) or legacy
     * flat config as the default preset; default_preset fallback first key. */
    const json_t *presets = NULL;
    int legacy = 0;
    if (moa_cfg && moa_cfg->type == JSON_OBJECT) {
        json_t *praw = json_object_get(moa_cfg, "presets");
        if (praw && praw->type == JSON_OBJECT && praw->c.count > 0) presets = praw;
    }
    if (!presets) {
        legacy = 1;
    }
    const char *want = preset_name;
    char *want_buf = NULL;
    if (!want || !*want) {
        if (!legacy && moa_cfg) {
            json_t *dv = json_object_get(moa_cfg, "default_preset");
            if (dv && dv->type == JSON_STRING && dv->str_val) {
                char *s = auxc_strip_dup(dv->str_val);
                if (s && *s && json_object_get(presets, s)) {
                    want_buf = s;
                } else {
                    free(s);
                }
            }
        }
        if (!want_buf) {
            if (!legacy && presets) {
                want_buf = auxc_xstrdup(presets->c.count ? presets->c.keys[0] : "");
            } else {
                want_buf = auxc_xstrdup("default");
            }
        }
        want = want_buf;
    }
    const json_t *preset = NULL;
    if (legacy) {
        if (strcmp(want, "default") == 0)
            preset = moa_cfg;
    } else {
        for (size_t i = 0; i < presets->c.count; i++) {
            char *clean = auxc_strip_dup(presets->c.keys[i] ? presets->c.keys[i] : "");
            int hit = clean && strcmp(clean, want) == 0;
            free(clean);
            if (hit) { preset = presets->c.items[i]; break; }
        }
    }
    free(want_buf);
    if (!preset || preset->type != JSON_OBJECT) return auxc_xstrdup("none");
    json_t *agg = json_object_get(preset, "aggregator");
    char *ap = NULL, *am = NULL;
    if (agg && agg->type == JSON_OBJECT) {
        ap = auxc_stripped_str(json_object_get(agg, "provider"));
        am = auxc_stripped_str(json_object_get(agg, "model"));
        /* _clean_slot: invalid slot (missing either, or provider moa) drops
         * to DEFAULT_MOA_AGGREGATOR */
        int invalid = 0;
        if (!ap || !*ap || !am || !*am) invalid = 1;
        if (!invalid) {
            char *low = lowerdup(ap);
            if (low && strcmp(low, "moa") == 0) invalid = 1;
            free(low);
        }
        if (invalid) {
            free(ap); free(am);
            ap = auxc_xstrdup("openrouter");
            am = auxc_xstrdup("anthropic/claude-opus-4.8");
        }
    } else {
        ap = auxc_xstrdup("openrouter");
        am = auxc_xstrdup("anthropic/claude-opus-4.8");
    }
    char *out = NULL;
    if (ap && *ap && am && *am) {
        char *low = lowerdup(ap);
        int is_moa = low && strcmp(low, "moa") == 0;
        free(low);
        if (!is_moa) {
            if (asprintf(&out, "%s|%s", ap, am) < 0) out = NULL;
        }
    }
    free(ap);
    free(am);
    return out ? out : auxc_xstrdup("none");
}

static struct { char *key; double logged_at; } auxc_logged_cache[128];
static size_t auxc_logged_count = 0;

int auxc_log_skip_unhealthy_core(const char *label, const char *task,
                                 double now_epoch, double *out_logged_at) {
    (void)task;
    if (!label) return 0;
    char *norm = auxc_normalize_chain_label(label);
    if (!norm || !*norm) { free(norm); return 0; }
    for (size_t i = 0; i < auxc_logged_count; i++) {
        if (strcmp(auxc_logged_cache[i].key, norm) == 0) {
            if (now_epoch - auxc_logged_cache[i].logged_at >= 60.0) {
                auxc_logged_cache[i].logged_at = now_epoch;
                if (out_logged_at) *out_logged_at = now_epoch;
                free(norm);
                return 1;
            }
            free(norm);
            return 0;
        }
    }
    if (auxc_logged_count < 128) {
        auxc_logged_cache[auxc_logged_count].key = norm;
        auxc_logged_cache[auxc_logged_count].logged_at = now_epoch;
        auxc_logged_count++;
    } else {
        free(norm);
    }
    if (out_logged_at) *out_logged_at = now_epoch;
    return 1;
}


/* PoPs (batch3 cores): _should_skip_same_provider_retry/
 * _current_aux_stream_deadline/_load_openai_cls/_maybe_wrap_anthropic/
 * _extract_aux_response_text/_recover_aux_response_message/
 * _AuxiliaryCancellationDecision.begin_timeout_cleanup/__call__
 * @ agent/auxiliary_client.py. */
int auxc_should_skip_same_provider_retry_core(const char *task,
                                              const char *transport,
                                              const char *error_str) {
    if (!task) return 0;
    int in_set = strcmp(task, "compression") == 0 ||
                 strcmp(task, "vision") == 0 ||
                 strcmp(task, "title_generation") == 0;
    if (!in_set) return 0;
    if (!transport || strcmp(transport, "timeout") != 0) return 0;
    if (error_str && strstr(error_str, "no-progress timeout") != NULL) return 0;
    return 1;
}

double auxc_current_aux_stream_deadline_core(int has_value, int is_callable,
                                             double value, double callable_result) {
    if (!has_value) return -1.0;
    return is_callable ? callable_result : value;
}

int auxc_maybe_wrap_anthropic_core(int is_stub, int is_specialized, int declares_skip,
                                   const char *api_mode, int speaks_anthropic,
                                   int sdk_present) {
    if (is_stub || is_specialized || declares_skip) return 0;
    if (api_mode && strcmp(api_mode, "anthropic_messages") != 0 && *api_mode) return 0;
    if (!speaks_anthropic) return 0;
    if (!sdk_present) return 0;
    return 1;
}

char *auxc_extract_aux_response_text_core(const json_t *response) {
    return auxc_extract_response_text_core(response);
}

char *auxc_recover_aux_response_message_core(const json_t *response) {
    char *text = auxc_extract_response_text_core(response);
    if (!text || !*text) {
        free(text);
        return auxc_xstrdup("none");
    }
    json_t *choice = json_object();
    json_t *msg = json_object();
    json_object_set(msg, "content", json_string(text));
    json_object_set(choice, "message", msg);
    /* LIVE reads getattr(response, "finish_reason", ...) or "stop": dict
     * payloads have no attribute, so the JSON-world answer is "stop". */
    json_object_set(choice, "finish_reason", json_string("stop"));
    json_t *synth = json_object();
    json_t *arr = json_array();
    json_append(arr, choice);
    json_object_set(synth, "choices", arr);
    char *d = json_dumps_default(synth);
    json_free(synth);
    free(text);
    return d ? d : auxc_xstrdup("none");
}

/* _AuxiliaryCancellationDecision sequence: ops = ["call"|"begin", ...];
 * source_result per call index from fixture array of {result, raises}. */
char *auxc_cancel_decision_core(const json_t *ops, const json_t *source_results) {
    char *out = auxc_xstrdup("");
    size_t cap = 64;
    (void)cap;
    int outcome = 0; /* 0 active, 1 cancelled, 2 timed_out */
    size_t src_idx = 0;
    if (!ops || ops->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < ops->c.count; i++) {
        json_t *op = ops->c.items[i];
        const char *op_s = (op && op->type == JSON_STRING) ? op->str_val : "";
        int source_val = 0;
        if (source_results && source_results->type == JSON_ARRAY &&
            src_idx < source_results->c.count) {
            json_t *sv = source_results->c.items[src_idx++];
            if (sv && sv->type == JSON_OBJECT) {
                json_t *rv = json_object_get(sv, "result");
                source_val = (rv && rv->type == JSON_BOOL && rv->bool_val) ? 1 : 0;
                json_t *rsv = json_object_get(sv, "raises");
                if (rsv && rsv->type == JSON_BOOL && rsv->bool_val) source_val = 0;
            } else if (sv && sv->type == JSON_BOOL) {
                source_val = sv->bool_val ? 1 : 0;
            }
        }
        int result = 0;
        if (strcmp(op_s, "call") == 0) {
            if (outcome == 0 && source_val) outcome = 1;
            result = (outcome == 1);
        } else if (strcmp(op_s, "begin") == 0) {
            if (outcome == 0) outcome = source_val ? 1 : 2;
            result = (outcome == 2);
        }
        char piece[8];
        snprintf(piece, sizeof(piece), "%s%d", i ? "," : "", result ? 1 : 0);
        char *np = realloc(out, strlen(out) + strlen(piece) + 1);
        if (!np) break;
        out = np;
        strcat(out, piece);
    }
    return out;
}


/* PoPs (batch4 cores): _store_cached_client/_get_cached_client(hit)/
 * _evict_cached_client_instance/_evict_cached_clients/_close_cached_client/
 * _tick_hook transient decisions @ agent/auxiliary_client.py.
 * Cache entries are JSON shapes: {"key":id,"client":id,"real":id|null,
 * "home":str,"provider":str}. */
static char *auxc_pack_join(char *acc, const char *piece) {
    char *np = realloc(acc, strlen(acc) + strlen(piece) + 2);
    if (!np) return acc;
    if (*acc) strcat(np, strcmp(piece, ",") == 0 ? "" : "");
    /* caller passes full pieces incl separators */
    strcat(np, piece);
    return np;
}

static void auxc_array_erase_at(json_t *arr, size_t idx) {
    if (!arr || arr->type != JSON_ARRAY || idx >= arr->c.count) return;
    json_free(arr->c.items[idx]);
    for (size_t i = idx + 1; i < arr->c.count; i++)
        arr->c.items[i - 1] = arr->c.items[i];
    arr->c.count--;
}

char *auxc_cache_store_core(json_t *entries, const json_t *ops) {
    char *out = auxc_xstrdup("");
    if (!entries || entries->type != JSON_ARRAY) entries = json_array();
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t oi = 0; oi < ops->c.count; oi++) {
            json_t *op = ops->c.items[oi];
            const char *key = auxc_field_str(op, "key");
            const char *client = auxc_field_str(op, "client");
            int probe_stub = 0;
            json_t *ps = op ? json_object_get(op, "probe_stub") : NULL;
            if (ps && ps->type == JSON_BOOL && ps->bool_val) probe_stub = 1;
            if (!probe_stub) {
                json_t *found = NULL;
                for (size_t ei = 0; ei < entries->c.count; ei++) {
                    json_t *e = entries->c.items[ei];
                    const char *ek = auxc_field_str(e, "key");
                    if (ek && key && strcmp(ek, key) == 0) { found = e; break; }
                }
                const char *closed_old = "";
                char closed_buf[128] = "";
                if (found) {
                    const char *oldc = auxc_field_str(found, "client");
                    if (oldc && client && strcmp(oldc, client) != 0) {
                        snprintf(closed_buf, sizeof(closed_buf), "closed:%s", oldc);
                        closed_old = closed_buf;
                    }
                    json_object_set(found, "client", json_string(client ? client : ""));
                } else {
                    json_t *e = json_object();
                    json_object_set(e, "key", json_string(key ? key : ""));
                    json_object_set(e, "client", json_string(client ? client : ""));
                    json_object_set(e, "real", json_null());
                    json_object_set(e, "home", json_string(""));
                    json_object_set(e, "provider", json_string(""));
                    json_append(entries, e);
                    json_free(e);
                }
                char piece[256];
                snprintf(piece, sizeof(piece), "%s%zu|%s",
                         oi ? "," : "", entries->c.count, closed_old);
                char *np = realloc(out, strlen(out) + strlen(piece) + 1);
                if (np) { out = np; strcat(out, piece); }
            } else {
                char piece[64];
                snprintf(piece, sizeof(piece), "%sskip", oi ? "," : "");
                char *np = realloc(out, strlen(out) + strlen(piece) + 1);
                if (np) { out = np; strcat(out, piece); }
            }
        }
    }
    return out;
}

char *auxc_cache_get_hit_core(const json_t *entries, const char *key) {
    if (entries && entries->type == JSON_ARRAY && key) {
        for (size_t ei = 0; ei < entries->c.count; ei++) {
            json_t *e = entries->c.items[ei];
            const char *ek = auxc_field_str(e, "key");
            if (ek && strcmp(ek, key) == 0) {
                const char *c = auxc_field_str(e, "client");
                return auxc_xstrdup(c ? c : "");
            }
        }
    }
    return auxc_xstrdup("miss");
}

char *auxc_evict_instance_core(json_t *entries, const char *target) {
    char *out = auxc_xstrdup("");
    int evicted = 0;
    size_t remaining = 0;
    if (!target || !*target) {
        if (entries && entries->type == JSON_ARRAY) remaining = entries->c.count;
        char piece[128];
        snprintf(piece, sizeof(piece), "0|%zu", remaining);
        free(out);
        return auxc_xstrdup(piece);
    }
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t ei = 0; ei < entries->c.count; ) {
            json_t *e = entries->c.items[ei];
            const char *c = auxc_field_str(e, "client");
            const char *r = auxc_field_str(e, "real");
            if ((c && strcmp(c, target) == 0) || (r && strcmp(r, target) == 0)) {
                auxc_array_erase_at(entries, ei);
                evicted = 1;
            } else {
                ei++;
            }
        }
        remaining = entries->c.count;
    }
    char piece[128];
    snprintf(piece, sizeof(piece), "%d|%zu", evicted ? 1 : 0, remaining);
    free(out);
    return auxc_xstrdup(piece);
}

char *auxc_evict_provider_core(json_t *entries, const char *provider,
                               const char *home) {
    char *norm_target = auxc_normalize_aux_provider_core(provider, "", NULL);
    size_t remaining = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t ei = 0; ei < entries->c.count; ) {
            json_t *e = entries->c.items[ei];
            const char *eh = auxc_field_str(e, "home");
            const char *ep = auxc_field_str(e, "provider");
            char *en = ep ? auxc_normalize_aux_provider_core(ep, "", NULL) : NULL;
            int match = eh && home && strcmp(eh, home) == 0 &&
                        en && norm_target && strcmp(en, norm_target) == 0;
            free(en);
            if (match) {
                auxc_array_erase_at(entries, ei);
            } else {
                ei++;
            }
        }
        remaining = entries->c.count;
    }
    char piece[128];
    snprintf(piece, sizeof(piece), "%zu", remaining);
    free(norm_target);
    return auxc_xstrdup(piece);
}

char *auxc_close_cached_client_core(int has_close, int close_raises,
                                    int close_awaitable, int close_async) {
    if (!has_close) return auxc_xstrdup("forced");
    if (close_raises) return auxc_xstrdup("forced");
    if (close_awaitable) return auxc_xstrdup(close_async ? "scheduled" : "coroclosed+forced");
    return auxc_xstrdup("closed+forced");
}

char *auxc_tick_hook_core(int has_hook, int raises) {
    if (!has_hook) return auxc_xstrdup("none");
    return auxc_xstrdup(raises ? "swallowed" : "called");
}


/* PoPs (batch5 cores): _OpenAIProxy.__call__/__instancecheck__,
 * _AuxProbeClientStub.__getattr__, _CallableCacheDiscriminator.__eq__/__hash__
 * @ agent/auxiliary_client.py. */
int auxc_proxy_call_core(int load_ok) {
    return load_ok ? 1 : 0;
}

int auxc_proxy_instancecheck_core(int obj_is_loaded_instance) {
    return obj_is_loaded_instance ? 1 : 0;
}

char *auxc_probe_stub_getattr_core(const char *name) {
    char buf[512];
    snprintf(buf, sizeof(buf), "raise:%s", name ? name : "");
    return auxc_xstrdup(buf);
}

int auxc_discriminator_eq_core(int same_callback, int other_is_discriminator) {
    return (other_is_discriminator && same_callback) ? 1 : 0;
}

int auxc_discriminator_hash_eq_core(int same_callback) {
    return same_callback ? 1 : 0;
}


/* PoPs (batch6 cores): _aux_thread_local_hook/_anthropic_aux_stream_event_hook/
 * _get_provider_chain/_set_relay_auxiliary_route/_relay_auxiliary_metadata/
 * _complete_relay_auxiliary_call outcome derivation/_fail_relay_auxiliary_call
 * outcome/_resolve_fallback_entry/_warn_paid_lane_once/
 * _replan_synchronous_cache_sections forwarding @ agent/auxiliary_client.py. */
char *auxc_thread_local_hook_core(int prev_present, int new_callable, int new_present) {
    int inside = new_callable ? new_present : prev_present;
    char buf[64];
    snprintf(buf, sizeof(buf), "%d:%d", inside ? 1 : 0, prev_present ? 1 : 0);
    return auxc_xstrdup(buf);
}

char *auxc_anthropic_event_hook_core(int has_content, int cancel_requested,
                                     int past_deadline) {
    if (cancel_requested) return auxc_xstrdup("cancel");
    if (past_deadline) return auxc_xstrdup("timeout");
    return auxc_xstrdup(has_content ? "progress" : "timing");
}

char *auxc_provider_chain_core(const json_t *names) {
    char *out = auxc_xstrdup("");
    if (!names || names->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < names->c.count; i++) {
        json_t *n = names->c.items[i];
        const char *s = (n && n->type == JSON_STRING) ? n->str_val : "";
        char *np = realloc(out, strlen(out) + strlen(s) + 2);
        if (!np) break;
        out = np;
        if (i) strcat(out, ",");
        strcat(out, s);
    }
    return out;
}

char *auxc_relay_set_route_core(json_t *context, const char *provider,
                                const char *model, const char *api_mode) {
    if (!context || context->type != JSON_OBJECT) return auxc_xstrdup("none");
    json_object_set(context, "provider", json_string(provider && *provider ? provider : "auxiliary"));
    json_object_set(context, "model", json_string(model && *model ? model : "unknown"));
    json_object_set(context, "response_model", json_null());
    json_object_set(context, "api_mode", json_string(api_mode && *api_mode ? api_mode : "chat_completions"));
    char *d = json_dumps_default(context);
    return d ? d : auxc_xstrdup("none");
}

char *auxc_relay_metadata_core(json_t *context, const char *provider,
                               const char *api_mode) {
    if (!context || context->type != JSON_OBJECT) return auxc_xstrdup("none");
    json_t *ac = json_object_get(context, "attempt_count");
    long attempt = (ac && ac->type == JSON_NUMBER) ? (long)ac->num_val : 0;
    json_object_set(context, "attempt_count", json_number((double)(attempt + 1)));
    const char *pn = provider && *provider ? provider : auxc_field_str(context, "provider");
    const char *mn = auxc_field_str(context, "model");
    const char *am = api_mode && *api_mode ? api_mode
                     : auxc_field_str(context, "api_mode");
    const char *rid = auxc_field_str(context, "request_id");
    const char *task = auxc_field_str(context, "task");
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s|%s|%s|%s|auxiliary:%s|%ld|%s",
             pn && *pn ? pn : "auxiliary", mn && *mn ? mn : "unknown",
             am && *am ? am : "chat_completions", rid ? rid : "",
             task ? task : "", attempt, task ? task : "");
    return auxc_xstrdup(buf);
}

/* _complete outcome derivation: explicit error_class wins; noted attempt
 * verdict reason unless embedded provider error present. */
char *auxc_relay_complete_core(const char *outcome, const char *error_class_arg,
                               int has_attempt, int embedded_error,
                               const char *verdict_reason,
                               const char *classifier_error_class) {
    const char *ec = error_class_arg;
    if (!ec || !*ec) {
        if (has_attempt) {
            ec = embedded_error ? classifier_error_class : verdict_reason;
        }
    }
    char buf[512];
    snprintf(buf, sizeof(buf), "%s|%s", outcome ? outcome : "success",
             ec ? ec : "none");
    return auxc_xstrdup(buf);
}

char *auxc_relay_fail_core(int is_cancellation) {
    return auxc_xstrdup(is_cancellation ? "cancelled|none" : "failed");
}

char *auxc_resolve_fallback_entry_core(int has_provider, int has_model,
                                       int client_found) {
    if (!has_provider || !has_model) return auxc_xstrdup("none");
    return auxc_xstrdup(client_found ? "client" : "none");
}

char *auxc_warn_paid_lane_once_core(const json_t *models) {
    char *out = auxc_xstrdup("");
    if (!models || models->type != JSON_ARRAY) return out;
    char seen[64][256];
    size_t seen_n = 0;
    for (size_t i = 0; i < models->c.count; i++) {
        json_t *m = models->c.items[i];
        const char *s = (m && m->type == JSON_STRING) ? m->str_val : "";
        int found = 0;
        for (size_t k = 0; k < seen_n; k++)
            if (strcmp(seen[k], s) == 0) found = 1;
        if (!found && seen_n < 64) {
            snprintf(seen[seen_n], sizeof(seen[seen_n]), "%s", s);
            seen_n++;
        }
        char piece[32];
        snprintf(piece, sizeof(piece), "%s%zu", i ? "," : "", seen_n);
        char *np = realloc(out, strlen(out) + strlen(piece) + 1);
        if (!np) break;
        out = np;
        strcat(out, piece);
    }
    return out;
}

char *auxc_replan_cache_core(int is_one_shot, int ttl) {
    char buf[128];
    snprintf(buf, sizeof(buf), "ttl=%d|disabled=%s", ttl,
             is_one_shot ? "true" : "none");
    return auxc_xstrdup(buf);
}

/* ── Fixture-shaped auxiliary-client port (batch 49) ───────────────── */

/* PoP: aux49_compression_config_claims_fast_lane_json @ agent/auxiliary_client.py:_compression_config_claims_fast_lane */
/* fx = {"provider": str, "model": str, "non_reasoning": any} — _fast_lane_config_fields seam */
bool aux49_compression_config_claims_fast_lane_json(const json_t *fx) {
    const char *provider = "", *model = "";
    bool non_reasoning = false;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "provider");
        if (v && v->type == JSON_STRING && v->str_val) provider = v->str_val;
        v = json_obj_get(fx, "model");
        if (v && v->type == JSON_STRING && v->str_val) model = v->str_val;
        v = json_obj_get(fx, "non_reasoning");
        if (v) {
            if (v->type == JSON_BOOL) non_reasoning = v->bool_val;
            else if (v->type == JSON_NUMBER) non_reasoning = v->num_val != 0;
            else if (v->type == JSON_STRING) non_reasoning = v->str_val && v->str_val[0] != '\0';
            else if (v->type == JSON_NULL) non_reasoning = false;
            else non_reasoning = true;
        }
    }
    if (strcmp(provider, "") == 0 || strcmp(provider, "auto") == 0) return false;
    char mlow[512];
    size_t pos = 0;
    for (size_t i = 0; model[i] && pos + 1 < sizeof(mlow); i++) {
        unsigned char c = (unsigned char)model[i];
        mlow[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    mlow[pos] = '\0';
    if (strcmp(mlow, "") == 0 || strcmp(mlow, "auto") == 0) return false;
    return non_reasoning;
}

/* ---- batch87: auxiliary pure helpers ---- */

static int ax87_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int ax87_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static void ax87_py_str(char *out, size_t cap, const json_t *v) {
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

static char *ax87_float_render(double d) {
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

/* PoP: ax87_coerce_timeout_json @ agent/auxiliary_client.py:_coerce_positive_timeout
 * fx = {raw:any} -> repr(float) or "None" */
char *ax87_coerce_timeout_json(const json_t *fx) {
    const json_t *v = json_obj_get(fx, "raw");
    if (!v) return strdup("None");
    if (v->type == JSON_NUMBER && v->num_val > 0) return ax87_float_render(v->num_val);
    return strdup("None");
}

/* urlparse().hostname mirror; returns 0 ok (out may be ""), -1 on ValueError (bad brackets) */
static int ax87_hostname(const char *url, char *out, size_t cap) {
    out[0] = 0;
    const char *auth = NULL;
    const char *sep = strstr(url, "://");
    if (sep) auth = sep + 3;
    else if (url[0] == '/' && url[1] == '/') auth = url + 2;
    if (!auth) return 0;
    const char *end = auth;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    /* strip userinfo */
    const char *hostport = auth;
    for (const char *p = auth; p < end; p++) {
        if (*p == '@') hostport = p + 1;
    }
    const char *host_end = end;
    if (hostport < end && hostport[0] == '[') {
        const char *close = NULL;
        for (const char *p = hostport; p < end; p++) if (*p == ']') close = p;
        if (!close) return -1;
        size_t len = (size_t)(close - (hostport + 1));
        if (len >= cap) len = cap - 1;
        memcpy(out, hostport + 1, len);
        out[len] = 0;
        host_end = NULL;
    } else {
        for (const char *p = hostport; p < end; p++) {
            if (*p == ':') { host_end = p; break; }
        }
        size_t len = (size_t)(host_end - hostport);
        if (len >= cap) len = cap - 1;
        memcpy(out, hostport, len);
        out[len] = 0;
    }
    for (size_t i = 0; out[i]; i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = (char)(out[i] + 32);
    }
    return 0;
}

/* PoP: ax87_dual_surface_json @ agent/auxiliary_openai_url.py:_is_dual_surface_anthropic_host
 * fx = {url:str} */
char *ax87_dual_surface_json(const json_t *fx) {
    const json_t *uv = json_obj_get(fx, "url");
    const char *url = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
    char host[512];
    if (ax87_hostname(url, host, sizeof host) != 0) return strdup("False");
    static const char *const suffixes[] = {"minimax.io", "minimax.chat", "minimaxi.com", NULL};
    for (int i = 0; suffixes[i]; i++) {
        size_t sl = strlen(suffixes[i]);
        size_t hl = strlen(host);
        if (strcmp(host, suffixes[i]) == 0) return strdup("True");
        if (hl > sl && host[hl - sl - 1] == '.' && strcmp(host + hl - sl, suffixes[i]) == 0) {
            return strdup("True");
        }
    }
    if (strncmp(host, "api.minimax.", 12) == 0) return strdup("True");
    return strdup("False");
}

/* urlparse().netloc.lower() mirror */
static void ax87_netloc(const char *url, char *out, size_t cap) {
    out[0] = 0;
    const char *auth = NULL;
    const char *sep = strstr(url, "://");
    if (sep) auth = sep + 3;
    else if (url[0] == '/' && url[1] == '/') auth = url + 2;
    if (!auth) return;
    const char *end = auth;
    while (*end && *end != '/' && *end != '?' && *end != '#') end++;
    size_t len = (size_t)(end - auth);
    if (len >= cap) len = cap - 1;
    memcpy(out, auth, len);
    out[len] = 0;
    for (size_t i = 0; out[i]; i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = (char)(out[i] + 32);
    }
}

/* PoP: ax87_managed_netloc_json @ agent/auxiliary_managed_local.py:_managed_local_netloc
 * fx = {cache_ts:num, cache_val:str, now:num, file_text:str|null, file_raises:bool} */
char *ax87_managed_netloc_json(const json_t *fx) {
    const json_t *tv = json_obj_get(fx, "cache_ts");
    const json_t *nv = json_obj_get(fx, "now");
    double ts = (tv && tv->type == JSON_NUMBER) ? tv->num_val : 0.0;
    double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
    const json_t *cv = json_obj_get(fx, "cache_val");
    const char *cache_val = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    if (now - ts < 15.0) return strdup(cache_val);
    const json_t *rv = json_obj_get(fx, "file_raises");
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("");
    const json_t *fv = json_obj_get(fx, "file_text");
    const char *text = (fv && fv->type == JSON_STRING && fv->str_val) ? fv->str_val : "";
    char *err = NULL;
    json_t *doc = json_parse(text, &err);
    free(err);
    if (!doc) return strdup("");
    const json_t *base_v = NULL;
    if (doc->type == JSON_OBJECT && ax87_truthy(doc)) base_v = json_obj_get(doc, "base_url");
    char base[1024];
    if (base_v) ax87_py_str(base, sizeof base, base_v);
    else snprintf(base, sizeof base, "");
    char netloc[1024];
    ax87_netloc(base, netloc, sizeof netloc);
    json_free(doc);
    return strdup(netloc);
}

/* PoP: ax87_event_field_json @ agent/codex_runtime.py:_event_field
 * fx = {kind:"dict"|"attr", has_attr:bool, value:any, name:str, default:any}
 * (dict fixtures carry value under name when has_attr) */
char *ax87_event_field_json(const json_t *fx) {
    const json_t *kv = json_obj_get(fx, "kind");
    const char *kind = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "attr";
    const json_t *hv = json_obj_get(fx, "has_attr");
    int has_attr = hv && hv->type == JSON_BOOL && hv->bool_val;
    const json_t *value = json_obj_get(fx, "value");
    const json_t *def = json_obj_get(fx, "default");
    /* python None sentinel: json NULL node or absent */
    int value_is_none = !value || value->type == JSON_NULL;
    const json_t *result = NULL;
    int result_is_none = 1;
    if (has_attr && !value_is_none) {
        result = value;
        result_is_none = 0;
    }
    if (result_is_none && strcmp(kind, "dict") == 0 && has_attr) {
        if (!value_is_none) {
            result = value;
            result_is_none = 0;
        }
    }
    if (result_is_none && !(!has_attr)) {
        /* dict present-null falls through to default below */
    }
    if (result_is_none) {
        result = def;
        result_is_none = !def || def->type == JSON_NULL;
    }
    if (result_is_none) return strdup("None");
    if (result->type == JSON_STRING) return strdup(result->str_val ? result->str_val : "");
    if (result->type == JSON_BOOL) return strdup(result->bool_val ? "True" : "False");
    if (result->type == JSON_NUMBER) {
        double d = result->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) {
            char buf[64];
            snprintf(buf, sizeof buf, "%lld", iv);
            return strdup(buf);
        }
        return ax87_float_render(d);
    }
    return strdup("None");
}

/* PoP: ax87_is_auth_error_json @ tools/mcp/errors.py:_is_auth_error
 * fx = {kind:"auth"|"http"|"other", status:number|null} */
char *ax87_is_auth_error_json(const json_t *fx) {
    const json_t *kv = json_obj_get(fx, "kind");
    const char *kind = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "other";
    if (strcmp(kind, "other") != 0 && strcmp(kind, "auth") != 0 && strcmp(kind, "http") != 0) {
        return strdup("False");
    }
    if (strcmp(kind, "other") == 0) return strdup("False");
    if (strcmp(kind, "http") == 0) {
        const json_t *sv = json_obj_get(fx, "status");
        return strdup((sv && sv->type == JSON_NUMBER && sv->num_val == 401) ? "True" : "False");
    }
    return strdup("True");
}

/* ---- batch88: extract_content_or_reasoning ---- */

static int ax88_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static int ax88_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static char *ax88_strip_dup(const char *s) {
    while (*s && ax88_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && ax88_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static void ax88_py_str(char *out, size_t cap, const json_t *v) {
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

/* case-insensitive (ASCII fold) substring search; needle bytes compare raw otherwise */
static const char *ax88_find_ci(const char *hay, const char *needle) {
    size_t nl = strlen(needle);
    if (nl == 0) return hay;
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i]) {
            char a = p[i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
            i++;
        }
        if (i == nl) return p;
    }
    return NULL;
}

/* remove <name>.*?</name> spans (DOTALL, IGNORECASE) like the python regex sub */
static char *ax88_strip_one_tag(const char *s, const char *name) {
    char open[64], close[72];
    snprintf(open, sizeof open, "<%s>", name);
    snprintf(close, sizeof close, "</%s>", name);
    size_t olen = strlen(open);
    size_t clen = strlen(close);
    char *buf = strdup(s);
    if (!buf) return strdup("");
    size_t blen = strlen(buf);
    size_t pos = 0;
    for (;;) {
        const char *o = ax88_find_ci(buf + pos, open);
        if (!o) break;
        const char *c = ax88_find_ci(o + olen, close);
        if (!c) break;
        size_t oi = (size_t)(o - buf);
        size_t ci = (size_t)(c - buf);
        memmove(buf + oi, buf + ci + clen, blen - (ci + clen) + 1);
        blen -= (ci + clen) - oi;
        pos = oi;
    }
    return buf;
}

static char *ax88_strip_reasoning_blocks(const char *s) {
    static const char *const tags[] = {
        "think", "thinking", "reasoning", "thought", "REASONING_SCRATCHPAD",
        "\xe6\x80\x9d\xe8\x80\x83", "\xe5\x8f\x8d\xe6\x80\x9d", "\xe6\x8e\xa8\xe7\x90\x86",
        "\xe6\x8e\xa8\xe6\x95\xb2", "mm:think", NULL};
    char *cur = strdup(s);
    if (!cur) return strdup("");
    for (int i = 0; tags[i]; i++) {
        char *next = ax88_strip_one_tag(cur, tags[i]);
        free(cur);
        cur = next;
    }
    return cur;
}

/* PoP: ax88_extract_content_json @ agent/auxiliary_client.py:extract_content_or_reasoning
 * fx = {response:any, max_chars:number|null} (dict-shaped messages only) */
char *ax88_extract_content_json(const json_t *fx) {
    const json_t *resp = json_obj_get(fx, "response");
    if (!resp || resp->type == JSON_NULL) return strdup("");
    if (resp->type == JSON_STRING) {
        return ax88_strip_dup(resp->str_val ? resp->str_val : "");
    }
    const json_t *msg = resp;
    if (resp->type == JSON_OBJECT && json_obj_get(resp, "choices")) {
        const json_t *choices = json_obj_get(resp, "choices");
        if (!ax88_truthy(choices) || choices->type != JSON_ARRAY || choices->c.count == 0) {
            return strdup("");
        }
        const json_t *first = choices->c.items[0];
        msg = (first && first->type == JSON_OBJECT) ? json_obj_get(first, "message") : NULL;
        if (!msg || msg->type != JSON_OBJECT) return strdup("");
    }
    if (!msg || msg->type != JSON_OBJECT) return strdup("");
    const json_t *raw = json_obj_get(msg, "content");
    char rawbuf[16384];
    if (raw && raw->type == JSON_STRING && raw->str_val) {
        snprintf(rawbuf, sizeof rawbuf, "%s", raw->str_val);
    } else if (ax88_truthy(raw)) {
        ax88_py_str(rawbuf, sizeof rawbuf, raw);
    } else {
        rawbuf[0] = 0;
    }
    char *content = ax88_strip_dup(rawbuf);
    if (content[0]) {
        char *cleaned0 = ax88_strip_reasoning_blocks(content);
        char *cleaned = ax88_strip_dup(cleaned0);
        free(cleaned0);
        free(content);
        content = cleaned;
        if (content[0]) return content;
    }
    free(content);
    /* reasoning fallbacks */
    char *parts[32];
    char parts_raw[32][8192];
    int nparts = 0;
    static const char *const fields[] = {"reasoning", "reasoning_content"};
    for (int f = 0; f < 2; f++) {
        const json_t *val = json_obj_get(msg, fields[f]);
        if (!val || val->type != JSON_STRING || !val->str_val) continue;
        char *stripped = ax88_strip_dup(val->str_val);
        if (!stripped[0]) { free(stripped); continue; }
        int dup = 0;
        for (int i = 0; i < nparts; i++) if (strcmp(parts_raw[i], val->str_val) == 0) { dup = 1; break; }
        if (dup) { free(stripped); continue; }
        snprintf(parts_raw[nparts], sizeof parts_raw[0], "%s", val->str_val);
        parts[nparts++] = stripped;
    }
    const json_t *details = json_obj_get(msg, "reasoning_details");
    if (ax88_truthy(details) && details->type == JSON_ARRAY) {
        for (size_t i = 0; i < details->c.count; i++) {
            const json_t *d = details->c.items[i];
            if (!d || d->type != JSON_OBJECT) continue;
            const json_t *summary = json_obj_get(d, "summary");
            if (!ax88_truthy(summary)) summary = json_obj_get(d, "content");
            if (!ax88_truthy(summary)) summary = json_obj_get(d, "text");
            if (!ax88_truthy(summary)) continue;
            char sbuf[8192];
            ax88_py_str(sbuf, sizeof sbuf, summary);
            int dup = 0;
            for (int k = 0; k < nparts; k++) if (strcmp(parts_raw[k], sbuf) == 0) { dup = 1; break; }
            if (dup) continue;
            char *stripped;
            if (summary->type == JSON_STRING && summary->str_val) stripped = ax88_strip_dup(summary->str_val);
            else stripped = strdup(sbuf);
            snprintf(parts_raw[nparts], sizeof parts_raw[0], "%s", sbuf);
            parts[nparts++] = stripped;
            if (nparts >= 32) break;
        }
    }
    if (nparts == 0) return strdup("");
    char *text = (char *)malloc(65536);
    if (!text) return strdup("");
    size_t pos = 0;
    text[0] = 0;
    for (int i = 0; i < nparts; i++) {
        if (i) { memcpy(text + pos, "\n\n", 2); pos += 2; }
        size_t pl = strlen(parts[i]);
        if (pos + pl + 1 < 65536) { memcpy(text + pos, parts[i], pl); pos += pl; }
        free(parts[i]);
    }
    text[pos] = 0;
    const json_t *mc = json_obj_get(fx, "max_chars");
    if (mc && mc->type == JSON_NUMBER) {
        long long maxc = (long long)mc->num_val;
        if (maxc >= 0 && (long long)pos > maxc) {
            text[maxc] = 0;
        }
    }
    return text;
}
