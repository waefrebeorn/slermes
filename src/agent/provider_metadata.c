/*
 * provider_metadata.c — Provider/model metadata lookup (P85).
 *
 * Central registry of model capabilities, context windows, and pricing.
 * Longer prefixes must come before shorter ones to avoid false matches.
 *
 * A18: models.dev integration — HTTP fetch + 3-tier cache.
 */

#include "provider_metadata.h"
#include "hermes_json.h"
#include "hermes_regex.h"   /* _extract_*_from_error: Python re patterns */
#include "noc_w8_imagetoken_c457d3.h"
#include "hermes_http.h"
#include "hermes_url_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>

/* Python float()/str(float) and _normalize_token_rates live in
 * port_model_metadata.c; the pricing extractor needs both. */
extern int py_float_parse(const json_t *v, double *out);
extern void py_float_str(double v, char *buf, size_t cap);
extern json_t *mm_normalize_token_rates(json_t *pricing, const json_t *unit);
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>

/* models.dev fetch constants */
#define MODELS_DEV_URL       "https://models.dev/api.json"
#define MODELS_DEV_CACHE_TTL 3600  /* 1 hour */
#define MODELS_DEV_TIMEOUT   10    /* 10s HTTP timeout */
#define MODELS_DEV_CACHE_FILE "models_dev_cache.json"

/* In-memory cache */
json_t *g_models_dev_cache = NULL;
time_t  g_models_dev_cache_time = 0;

/* Parse a capability name string (e.g. "vision", "streaming") into a bitmask.
 * Returns 0 on unknown. Comma-separated or space-separated multiple values. */
model_capability_t model_capability_parse(const char *name) {
    if (!name || !*name) return 0;
    model_capability_t caps = 0;
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", name);
    char *save = NULL;
    const char *tok = strtok_r(buf, " ,", &save);
    while (tok) {
        if (strcasecmp(tok, "vision") == 0) caps |= MODEL_CAP_VISION;
        else if (strcasecmp(tok, "streaming") == 0) caps |= MODEL_CAP_STREAMING;
        else if (strcasecmp(tok, "thinking") == 0 ||
                 strcasecmp(tok, "reasoning") == 0) caps |= MODEL_CAP_THINKING;
        else if (strcasecmp(tok, "fc") == 0 ||
                 strcasecmp(tok, "function_calling") == 0 ||
                 strcasecmp(tok, "tool_calling") == 0 ||
                 strcasecmp(tok, "tools") == 0) caps |= MODEL_CAP_FUNCTION_CALLING;
        else if (strcasecmp(tok, "structured_output") == 0 ||
                 strcasecmp(tok, "json") == 0) caps |= MODEL_CAP_STRUCTURED_OUTPUT;
        else if (strcasecmp(tok, "code") == 0 ||
                 strcasecmp(tok, "code_execution") == 0) caps |= MODEL_CAP_CODE_EXECUTION;
        else if (strcasecmp(tok, "caching") == 0 ||
                 strcasecmp(tok, "context_caching") == 0) caps |= MODEL_CAP_CONTEXT_CACHING;
        tok = strtok_r(NULL, " ,", &save);
    }
    return caps;
}

/* Capability name lookup (returns static ptr, not thread-safe) */
const char *model_capability_name(model_capability_t cap) {
    switch (cap) {
        case MODEL_CAP_VISION: return "vision";
        case MODEL_CAP_FUNCTION_CALLING: return "fc";
        case MODEL_CAP_STREAMING: return "streaming";
        case MODEL_CAP_THINKING: return "thinking";
        case MODEL_CAP_STRUCTURED_OUTPUT: return "json";
        case MODEL_CAP_CODE_EXECUTION: return "code";
        case MODEL_CAP_CONTEXT_CACHING: return "caching";
        default: return "";
    }
}

/* ================================================================
 *  Provider metadata
 * ================================================================ */

/* ── extern functions from models_dev.c ──────────────────────────────── */
extern bool has_cost_data(json_t *entry);
extern bool supports_vision(json_t *entry);
extern bool supports_pdf(json_t *entry);
extern bool supports_audio_input(json_t *entry);
extern const char *models_dev_lookup_provider(const char *provider);
extern char *get_models_dev_cache_path(void);
extern double disk_cache_age_seconds(void);

/* extract_context and models_dev_lookup_provider are defined in models_dev.c */
extern int extract_context(json_t *entry);

/* Port of Python: extract_context */
static const provider_metadata_t PROVIDERS[] = {
    {"openai",      "OpenAI",       "https://api.openai.com/v1",         true,  true,  true},
    {"anthropic",   "Anthropic",    "https://api.anthropic.com/v1",      true,  true,  true},
    {"google",      "Google AI",    "https://generativelanguage.googleapis.com/v1beta", true, false, true},
    {"deepseek",    "DeepSeek",     "https://api.deepseek.com/v1",       true,  true,  true},
    {"openrouter",  "OpenRouter",   "https://openrouter.ai/api/v1",      true,  false, true},
    {"groq",        "Groq",         "https://api.groq.com/openai/v1",    true,  false, true},
    {"together",    "Together AI",  "https://api.together.xyz/v1",       true,  false, true},
    {"xai",         "xAI",          "https://api.x.ai/v1",               true,  false, true},
    {"azure",       "Azure OpenAI", "https://YOUR_RESOURCE.openai.azure.com", true, true, true},
    {"bedrock",     "AWS Bedrock",  "",                                   true,  true,  true},
    {"nous",        "Nous Research","https://inference-api.nousresearch.com/v1",  true,  false, true},
    {"alibaba",     "Alibaba Qwen", "https://dashscope.aliyuncs.com/compatible-mode/v1", true, false, true},
    {"stepfun",     "StepFun",      "https://api.stepfun.com/v1",          true,  false, true},
    {"minimax",     "MiniMax",      "https://api.minimax.chat/v1",         true,  false, true},
    {"novita",      "Novita AI",    "https://api.novita.ai/v3/openai",     true,  false, true},
    {"zai",         "Zhipu AI",     "https://open.bigmodel.cn/api/paas/v4",true,  false, true},
    /* More OpenAI-compat providers (G41-G51) */
    {"huggingface", "Hugging Face", "https://huggingface.co/api/inference/v1", true, false, true},
    {"arcee",       "Arcee AI",     "https://api.arcee.ai/v1",                true, false, true},
    {"ollama_cloud","Ollama Cloud", "https://api.ollama.cloud/v1",            true, false, true},
    {"nvidia",      "Nvidia NIM",   "https://api.nvcf.nvidia.com/v1",         true, false, true},
    {"gmi",         "GMI",          "https://api.gmi.com/v1",                 true, false, true},
    {"kilocode",    "KiloCode",     "https://api.kilocode.ai/v1",             true, false, true},
    {"kimi",        "Kimi Coding",  "https://api.moonshot.cn/v1",             true, false, true},
    {"ai_gateway",  "AI Gateway",   "https://gateway.ai.cloudflare.com/v1",   true, false, true},
    {"azure_foundry","Azure AI Foundry","https://YOUR_PROJECT.openai.azure.com", true, true, true},
    {"xiaomi",      "Xiaomi",       "https://api.xiaomi.com/v1",              true, false, true},
    {"qwen_oauth",  "Qwen OAuth",   "https://dashscope.aliyuncs.com/v1",      true, false, true},
    {"primeintellect","PrimeIntellect","https://api.pinference.ai/api/v1",   true, false, true},
    {NULL, NULL, NULL, false, false, false},
};

/* ================================================================
 *  Model metadata — longer prefixes first
 * ================================================================ */

static const model_metadata_t MODELS[] = {
    /* OpenAI */
    {"gpt-4.1",        "GPT-4.1",      1048576, 32768, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_STRUCTURED_OUTPUT|MODEL_CAP_CONTEXT_CACHING,   2.00,  8.00},
    {"gpt-4o-mini",    "GPT-4o Mini",   131072, 16384, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_STRUCTURED_OUTPUT,   0.15,  0.60},
    {"gpt-4o",         "GPT-4o",        131072, 16384, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_STRUCTURED_OUTPUT|MODEL_CAP_CONTEXT_CACHING,   2.50, 10.00},
    {"gpt-4-turbo",    "GPT-4 Turbo",   131072,  4096, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,  10.00, 30.00},
    {"gpt-4",          "GPT-4",          32768,  4096, MODEL_CAP_FUNCTION_CALLING,  30.00, 60.00},
    {"gpt-3.5",        "GPT-3.5 Turbo",  16384,  4096, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   0.50,  1.50},
    {"o1",             "o1",             131072, 32768, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING,  15.00, 60.00},
    {"o3-mini",        "o3-mini",        131072, 32768, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING,   1.10,  4.40},
    /* Anthropic */
    {"claude-3.5-sonnet", "Claude 3.5 Sonnet", 131072, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING|MODEL_CAP_CONTEXT_CACHING,   3.00, 15.00},
    {"claude-3.5-haiku",  "Claude 3.5 Haiku",  131072, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   0.80,  4.00},
    {"claude-3-opus",     "Claude 3 Opus",      65536, 4096, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,  15.00, 75.00},
    {"claude-fable-5", "Claude Fable 5", 1000000, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING|MODEL_CAP_CONTEXT_CACHING,   3.00, 15.00},
    {"claude-4",       "Claude 4",       131072, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING|MODEL_CAP_CONTEXT_CACHING,   3.00, 15.00},
    /* Google */
    {"gemini-2.0-pro",  "Gemini 2.0 Pro",  1048576, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   2.00,  8.00},
    {"gemini-2.0-flash","Gemini 2.0 Flash", 1048576, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   0.10,  0.40},
    {"gemini-1.5-pro",  "Gemini 1.5 Pro",   2097152, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   3.50, 10.50},
    {"gemini-1.5-flash","Gemini 1.5 Flash", 1048576, 8192, MODEL_CAP_VISION|MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   0.075, 0.30},
    /* DeepSeek */
    {"deepseek-v4",      "DeepSeek v4",      65536, 8192, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   0.27,  1.10},
    {"deepseek-chat",    "DeepSeek Chat",    65536, 8192, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_CONTEXT_CACHING,   0.27,  1.10},
    {"deepseek-reasoner","DeepSeek Reasoner",65536, 8192, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING|MODEL_CAP_CONTEXT_CACHING,   0.55,  2.19},
    {"laguna-m.1",     "Laguna M.1",     131072, 4096, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   0.00,  0.00},
    {"nemotron-3-ultra","Nemotron 3 Ultra",131072, 8192, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   0.00,  0.00},
    {"nemotron-3-super","Nemotron 3 Super",131072, 8192, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   0.35,  0.40},
    {"nemotron-3-nano", "Nemotron 3 Nano", 131072, 4096, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   0.30,  0.35},
    {"PrimeIntellect/INTELLECT-4", "INTELLECT-4", 1048576, 131072, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING|MODEL_CAP_THINKING, 0.00, 0.00},
    /* Default fallback */
    {NULL,               "Unknown",         32768, 4096, MODEL_CAP_FUNCTION_CALLING|MODEL_CAP_STREAMING,   1.00,  4.00},
};

/* ================================================================
 *  Implementation
 * ================================================================ */

const model_metadata_t *model_metadata_find(const char *model_name) {
    if (!model_name) return NULL;
    for (int i = 0; MODELS[i].model_prefix; i++) {
        if (strncasecmp(model_name, MODELS[i].model_prefix, strlen(MODELS[i].model_prefix)) == 0)
            return &MODELS[i];
    }
    return NULL; /* No match */
}

const provider_metadata_t *provider_metadata_find(const char *provider_name) {
    if (!provider_name) return NULL;
    for (int i = 0; PROVIDERS[i].provider_name; i++) {
        if (strcasecmp(provider_name, PROVIDERS[i].provider_name) == 0)
            return &PROVIDERS[i];
    }
    return NULL;
}

bool model_name_has_capability(const char *model_name, model_capability_t cap) {
    const model_metadata_t *meta = model_metadata_find(model_name);
    return model_has_capability(meta, cap);
}

int model_context_window(const char *model_name) {
    const model_metadata_t *meta = model_metadata_find(model_name);
    return meta ? meta->context_window : -1;
}

int model_max_output(const char *model_name) {
    const model_metadata_t *meta = model_metadata_find(model_name);
    return meta ? meta->max_output : -1;
}

/* Port of Python agent/insights.py:_estimate_cost(). Also usage_pricing.py:estimate_usage_cost(). */
double model_estimate_cost(const char *model, long long input_tokens, long long output_tokens) {
    const model_metadata_t *meta = model_metadata_find(model);
    if (!meta) {
        /* Use fallback */
        meta = &MODELS[sizeof(MODELS)/sizeof(MODELS[0]) - 1];
    }
    double input_cost = (double)input_tokens / 1000000.0 * meta->input_per_1m;
    double output_cost = (double)output_tokens / 1000000.0 * meta->output_per_1m;
    return input_cost + output_cost;
}

char *model_metadata_list_json(void) {
    json_node_t *root = json_array();
    for (int i = 0; MODELS[i].model_prefix; i++) {
        json_node_t *entry = json_object();
        json_set(entry, "model", json_string(MODELS[i].model_prefix));
        json_set(entry, "family", json_string(MODELS[i].family));
        json_set(entry, "context_window", json_number(MODELS[i].context_window));
        json_set(entry, "max_output", json_number(MODELS[i].max_output));
        json_append(root, entry);
    }
    char *result = json_serialize_pretty(root, 2);
    json_free(root);
    return result;
}

/* List models filtered by required capabilities */
char *model_metadata_list_filtered_json(model_capability_t required_caps) {
    json_node_t *root = json_array();
    for (int i = 0; MODELS[i].model_prefix; i++) {
        if (required_caps != 0 && (MODELS[i].caps & required_caps) != required_caps)
            continue;
        json_node_t *entry = json_object();
        json_set(entry, "model", json_string(MODELS[i].model_prefix));
        json_set(entry, "family", json_string(MODELS[i].family));
        json_set(entry, "context_window", json_number(MODELS[i].context_window));
        json_set(entry, "max_output", json_number(MODELS[i].max_output));
        json_set(entry, "caps", json_number((double)MODELS[i].caps));
        json_append(root, entry);
    }
    char *result = json_serialize_pretty(root, 2);
    json_free(root);
    return result;
}

/* Format capability bitmask as comma-separated string */
void model_capability_format(model_capability_t caps, char *buf, size_t bufsz) {
    if (!buf || bufsz == 0) return;
    buf[0] = '\0';
    size_t pos = 0;
    #define APPEND_CAP(flag, name) do { \
        if (caps & flag) { \
            size_t nlen = strlen(name); \
            if (pos + nlen + 2 < bufsz) { \
                if (pos > 0) { buf[pos++] = ','; buf[pos] = '\0'; } \
                memcpy(buf + pos, name, nlen); \
                pos += nlen; \
                buf[pos] = '\0'; \
            } \
        } \
    } while(0)
    APPEND_CAP(MODEL_CAP_VISION, "vision");
    APPEND_CAP(MODEL_CAP_FUNCTION_CALLING, "fc");
    APPEND_CAP(MODEL_CAP_STREAMING, "streaming");
    APPEND_CAP(MODEL_CAP_THINKING, "thinking");
    APPEND_CAP(MODEL_CAP_STRUCTURED_OUTPUT, "json");
    APPEND_CAP(MODEL_CAP_CODE_EXECUTION, "code");
    APPEND_CAP(MODEL_CAP_CONTEXT_CACHING, "caching");
    #undef APPEND_CAP
}

char *provider_metadata_list_json(void) {
    json_node_t *root = json_array();
    for (int i = 0; PROVIDERS[i].provider_name; i++) {
        json_node_t *entry = json_object();
        json_set(entry, "name", json_string(PROVIDERS[i].provider_name));
        json_set(entry, "display_name", json_string(PROVIDERS[i].display_name));
        json_set(entry, "base_url", json_string(PROVIDERS[i].base_url));
        json_set(entry, "supports_streaming", json_bool(PROVIDERS[i].supports_streaming));
        json_set(entry, "supports_thinking", json_bool(PROVIDERS[i].supports_thinking));
        json_set(entry, "supports_tool_calling", json_bool(PROVIDERS[i].supports_tool_calling));
        json_append(root, entry);
    }
    char *result = json_serialize_pretty(root, 2);
    json_free(root);
    return result;
}

/* ================================================================
 *  P158: API Key Security
 * ================================================================ */

bool provider_url_is_trusted(const char *provider_name, const char *url) {
    if (!provider_name || !url) return false;
    if (!url_has_valid_scheme(url)) return false;

    /* Look up provider metadata */
    const provider_metadata_t *meta = provider_metadata_find(provider_name);
    if (!meta || !meta->base_url || !*meta->base_url) {
        /* Unknown provider — trust by default (defensive) */
        return true;
    }

    /* Extract hostname from the provider's known base_url */
    char *expected_host = url_extract_hostname(meta->base_url);
    if (!expected_host) {
        /* Can't extract from metadata — trust by default */
        return true;
    }

    /* Check if URL host matches provider's authoritative host */
    bool trusted = url_host_matches(url, expected_host);
    free(expected_host);

    if (!trusted) {
        fprintf(stderr, "[provider-security] WARNING: URL %s does not match "
                "provider %s's known endpoint %s — not sending API key\n",
                url, provider_name, meta->base_url);
    }

    return trusted;
}

char *provider_derive_api_key_name(const char *provider_name, const char *base_url) {
    if (!provider_name && !base_url) return NULL;

    const char *src = NULL;
    char stripped[256] = "";  /* hoisted to function scope — src may point here beyond inner block */

    /* First try: extract hostname from base_url */
    if (base_url && *base_url) {
        char *host = url_extract_hostname(base_url);
        if (host) {
            char host_lower[256];
            size_t hl = 0;
            for (const char *p = host; *p && hl < sizeof(host_lower) - 1; p++) {
                host_lower[hl++] = tolower((unsigned char)*p);
            }
            host_lower[hl] = '\0';

            /* Common API subdomains to skip */
            static const char *prefixes[] = {
                "api.", "api-", "openapi.", "rest.", "ws.", "gateway.",
                "generativelanguage.", NULL
            };

            for (int pi = 0; prefixes[pi]; pi++) {
                size_t plen = strlen(prefixes[pi]);
                if (strncmp(host_lower, prefixes[pi], plen) == 0) {
                    const char *rest = host_lower + plen;
                    const char *dot = strchr(rest, '.');
                    if (dot) {
                        size_t root_len = (size_t)(dot - rest);
                        if (root_len > 0 && root_len < sizeof(stripped)) {
                            memcpy(stripped, rest, root_len);
                            stripped[root_len] = '\0';
                            src = stripped;
                        }
                    }
                    break;
                }
            }

            /* If no prefix stripped, use the first label */
            if (!src && hl > 0) {
                const char *dot = strchr(host_lower, '.');
                if (dot) {
                    size_t first_len = (size_t)(dot - host_lower);
                    if (first_len > 0 && first_len < sizeof(stripped)) {
                        memcpy(stripped, host_lower, first_len);
                        stripped[first_len] = '\0';
                        src = stripped;
                    }
                }
            }

            free(host);
        }
    }

    /* Second try: use provider name directly */
    if (!src && provider_name) {
        const provider_metadata_t *meta = provider_metadata_find(provider_name);
        if (meta && meta->provider_name) {
            src = meta->provider_name;
        } else {
            src = provider_name;
        }
    }

    if (!src) return NULL;

    /* Build env var name: VENDOR_API_KEY (uppercase, underscores for hyphens) */
    char result[128];
    int pos = 0;
    for (const char *p = src; *p && pos < (int)sizeof(result) - 12; p++) {
        if (*p == '-' || *p == ' ') {
            result[pos++] = '_';
        } else {
            result[pos++] = toupper((unsigned char)*p);
        }
    }
    const char *suffix = "_API_KEY";
    size_t slen = strlen(suffix);
    if ((size_t)pos + slen < sizeof(result)) {
        memcpy(result + pos, suffix, slen + 1);
    } else {
        return NULL;
    }

    return strdup(result);
}

/* Port of Python agent/models_dev.py:supports_vision(). */
/* ================================================================
 *  L06: supports_vision config override
 * ================================================================ */

/* PoP: model_supports_vision @ agent/models_dev.py:supports_vision */
bool model_supports_vision(const char *model_name, const provider_config_t *provider_cfg) {
    if (!model_name) return false;

    /* 1. Config override takes precedence */
    if (provider_cfg && provider_cfg->supports_vision) {
        return true;
    }

    /* 2. S06: Check per-model vision overrides (comma-separated prefixes) */
    if (provider_cfg && provider_cfg->vision_overrides[0]) {
        char buf[1024];
        strncpy(buf, provider_cfg->vision_overrides, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        char *tok = buf;
        while (tok && *tok) {
            while (*tok == ' ' || *tok == ',') tok++;
            if (!*tok) break;
            char *end = tok;
            while (*end && *end != ',') end++;
            int is_last = (*end == '\0');
            *end = '\0';
            /* Trim trailing whitespace */
            char *trim = end - 1;
            while (trim >= tok && *trim == ' ') { *trim = '\0'; trim--; }
            if (*tok && strncasecmp(model_name, tok, strlen(tok)) == 0) {
                return true;
            }
            tok = is_last ? NULL : end + 1;
        }
    }

    /* 3. Fall back to metadata lookup */
    return model_name_has_capability(model_name, MODEL_CAP_VISION);
}


/* ================================================================
 *  A18: models.dev Integration — HTTP fetch + 3-tier cache
 *  Forward declarations for functions used within this section.
 * ================================================================ */
/* Port of Python: extract_context */

/* Port of Python agent/models_dev.py:_disk_cache_age_seconds().
 * Return age in seconds of the disk cache file, or -1 if missing/unreadable. */
/* Port of Python: disk_cache_age_seconds */

/* Port of Python agent/models_dev.py:_load_disk_cache().
 * Load models.dev cache from disk. Returns parsed JSON or NULL. */

/* Port of Python agent/models_dev.py:_save_disk_cache().
 * Save models.dev data to disk cache. */
/* Port of Python: save_disk_cache */

/* Fetch models.dev data from network. Returns parsed JSON or NULL. */

/* Port of Python agent/models_dev.py:fetch_models_dev().
 * Fetch models.dev data with 3-tier cache: in-memory -> disk -> network.
 * Returns parsed JSON (root is a JSON object keyed by provider ID),
 * or NULL if all sources fail. */

/* Port of Python agent/models_dev.py:lookup_models_dev_context().
 * Look up context window from models.dev data.
 * Returns context window, or -1 if not found. */

/* Port of Python agent/models_dev.py:_extract_context().
 * Extract context_length from a model entry's "limit" sub-object.
 * Returns context_window (int) or -1 if invalid/zero. */
/* PoP: extract_context @ agent/models_dev.py:_extract_context */
int extract_context(json_t *entry) {
    if (!entry || entry->type != JSON_OBJECT) return -1;
    json_t *limit = json_obj_get(entry, "limit");
    if (!limit || limit->type != JSON_OBJECT) return -1;
    json_t *ctx = json_obj_get(limit, "context");
    if (!ctx || ctx->type != JSON_NUMBER || ctx->num_val <= 0) return -1;
    return (int)ctx->num_val;
}

/* Convert models.dev data to a flat JSON array string for /model list.
 * Returns malloc'd JSON string, caller must free(). */

/* ================================================================
 *  Provider mapping: Hermes → models.dev IDs (port of PROVIDER_TO_MODELS_DEV)
 * ================================================================ */


const char *models_dev_resolve_hermes_provider(const char *provider) {
    return models_dev_lookup_provider(provider);
}

/* ================================================================
 *  Model capability queries (port of models_dev.py query functions)
 * ================================================================ */

/** Find provider models dict from models.dev data by resolved provider ID. */
/* Port of Python agent/models_dev.py:_get_provider_models(). */

/* Port of Python agent/models_dev.py:_find_model_entry().
 * Find model entry by exact match, then case-insensitive fallback. */

/* Get model capabilities from models.dev as JSON string.
 * Port of Python agent/models_dev.py:get_model_capabilities(). */

/* Check if a model ID should be hidden from provider catalog.
 * Port of Python agent/models_dev.py:_should_hide_from_provider_catalog(). */

/* Check if model ID matches noise patterns (TTS, embedding, previews, etc.)
 * Port of Python agent/models_dev.py:_NOISE_PATTERNS (regex pattern). */

/* List all non-hidden model IDs for a provider.
 * Port of Python agent/models_dev.py:list_provider_models(). */

/* List agentic model IDs (tool_call=true, filtered).
 * Port of Python agent/models_dev.py:list_agentic_models(). */

/* Get provider metadata as JSON string.
 * Port of Python agent/models_dev.py:get_provider_info(). */

/* Get full model metadata as JSON string.
 * AG26: Port of Python agent/models_dev.py:_parse_model_info()
 * Port of Python agent/models_dev.py:get_model_info() + _parse_model_info(). */

/* ================================================================
 * ModelCapabilities helper functions (port of Python ModelCapabilities class methods)
 * AG26: Port of Python agent/models_dev.py:ModelCapabilities.has_cost_data()
 * AG26: Port of Python agent/models_dev.py:ModelCapabilities.supports_pdf()
 * AG26: Port of Python agent/models_dev.py:ModelCapabilities.supports_audio_input()
 * AG26: Port of Python agent/models_dev.py:ModelCapabilities.format_cost()
 * AG26: Port of Python agent/models_dev.py:ModelCapabilities.format_capabilities()
 * These operate on a raw models.dev model entry JSON object,
 * not on a C struct — matching the dataclass + JSON query pattern.
 * ================================================================ */

/* Port of Python agent/models_dev.py:ModelCapabilities.has_cost_data().
 * Check if a model entry has meaningful cost data. */
/* PoP: capability @ agent/models_dev.py:has_cost_data */
/* Port of Python agent/models_dev.py:has_cost_data(). */

/* Port of Python agent/models_dev.py:ModelCapabilities.supports_vision().
 * Check if model entry has vision capability (attachment flag or "image" in input_modalities). */

/* Port of Python agent/models_dev.py:ModelCapabilities.supports_pdf().
 * Check if "pdf" is in input_modalities. */
/* PoP: models_dev_get_provider_info_json @ agent/models_dev.py:supports_pdf */
/* Port of Python agent/models_dev.py:supports_pdf(). */

/* Port of Python agent/models_dev.py:_parse_provider_info().
 * Logic inlined in models_dev_get_provider_info_json() above. */


/* ================================================================
 *  R10: Provider utility functions — ported from model_metadata.py
 * ================================================================ */

/* Normalize a base URL: strip whitespace and trailing slash.
 * Port of Python model_metadata._normalize_base_url().
 * Returns malloc'd string, caller must free(). */
/* PoP: provider_normalize_base_url @ agent/model_metadata.py:_normalize_base_url */
char *provider_normalize_base_url(const char *base_url) {
    if (!base_url || !*base_url) return NULL;

    /* Skip leading whitespace */
    const char *start = base_url;
    while (*start && isspace((unsigned char)*start)) start++;
    if (!*start) return NULL;

    /* Find end (before trailing whitespace) */
    const char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) end--;

    /* Strip trailing slash */
    if (*end == '/') end--;

    size_t len = (size_t)(end - start + 1);
    char *result = malloc(len + 1);
    if (!result) return NULL;
    memcpy(result, start, len);
    result[len] = '\0';
    return result;
}

/* Strip a recognized provider prefix from a model name.
 * Port of Python model_metadata._strip_provider_prefix().
 * Handles "provider/" prefix format: "openrouter/gpt-4" → "gpt-4".
 * Handles "provider:" prefix format: "openrouter:gpt-4" → "gpt-4".
 * Preserves model:tag format like "qwen3.5:27b" (not a provider prefix).
 * Returns malloc'd string, caller must free(). Returns NULL on error. */
char *provider_strip_prefix(const char *model) {
    if (!model || !*model) return NULL;

    /* Skip if starts with http (URL, not model name) */
    if (strncmp(model, "http", 4) == 0)
        return strdup(model);

    /* Check for "provider/" format (last slash) */
    const char *slash = strrchr(model, '/');
    if (slash && slash != model) {
        /* Check if prefix looks like a provider name (no dots, no digits at start) */
        size_t prefix_len = (size_t)(slash - model);
        if (prefix_len > 0 && prefix_len < 64) {
            return strdup(slash + 1);
        }
    }

    /* Check for "provider:" format (first colon, but not model:tag) */
    const char *colon = strchr(model, ':');
    if (colon && colon != model) {
        size_t prefix_len = (size_t)(colon - model);
        if (prefix_len > 0 && prefix_len < 64) {
            /* Check if suffix looks like a tag (e.g. "7b", "latest", "q4_0") */
            const char *suffix = colon + 1;
            /* Simple heuristic: if suffix starts with a digit or is short, it's a tag */
            bool looks_like_tag = false;
            if (isdigit((unsigned char)*suffix))
                looks_like_tag = true;
            else if (strncmp(suffix, "latest", 6) == 0 ||
                     strncmp(suffix, "stable", 6) == 0 ||
                     strncmp(suffix, "instruct", 8) == 0 ||
                     strncmp(suffix, "text", 4) == 0)
                looks_like_tag = true;

            if (!looks_like_tag)
                return strdup(suffix);
        }
    }

    /* No prefix detected — return copy */
    return strdup(model);
}

/* Check if a URL points to a local or private endpoint.
 * Port of Python model_metadata.is_local_endpoint().
 * Recognises loopback, container DNS (host.docker.internal),
 * RFC-1918 private ranges, link-local, and Tailscale CGNAT.
 * Returns true if the host is local/private. */
/* PoP: is_local_endpoint @ agent/model_metadata.py:is_local_endpoint */
bool is_local_endpoint(const char *base_url) {
    if (!base_url || !*base_url) return false;

    /* Normalize */
    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) return false;

    /* Add scheme if missing */
    char url_buf[1024];
    if (strstr(normalized, "://")) {
        snprintf(url_buf, sizeof(url_buf), "%s", normalized);
    } else {
        snprintf(url_buf, sizeof(url_buf), "http://%s", normalized);
    }
    free(normalized);

    /* Extract hostname — handle IPv6 literal URLs separately */
    char host_buf[256];
    const char *host = NULL;

    /* Check for IPv6 bracketed address */
    const char *scheme_end = strstr(url_buf, "://");
    if (scheme_end) {
        const char *host_start = scheme_end + 3;
        if (*host_start == '[') {
            /* IPv6 literal: extract between brackets */
            const char *close_bracket = strchr(host_start + 1, ']');
            if (close_bracket) {
                size_t ipv6_len = (size_t)(close_bracket - host_start - 1);
                if (ipv6_len < sizeof(host_buf) - 1) {
                    memcpy(host_buf, host_start + 1, ipv6_len);
                    host_buf[ipv6_len] = '\0';
                    host = host_buf;
                }
            }
        }
    }

    /* Fallback: use url_extract_hostname for non-IPv6 */
    if (!host) {
        char *h = url_extract_hostname(url_buf);
        if (!h || !*h) return false;
        snprintf(host_buf, sizeof(host_buf), "%s", h);
        host = host_buf;
        free(h);
    }

    if (!host || !*host) return false;

    bool result = false;

    /* Check known local hosts */
    static const char *local_hosts[] = {
        "localhost", "127.0.0.1", "::1", "0.0.0.0", "127.0.1.1", NULL
    };
    for (int i = 0; local_hosts[i]; i++) {
        if (strcasecmp(host, local_hosts[i]) == 0) {
            result = true;
            goto done;
        }
    }

    /* Check container DNS suffixes */
    static const char *container_suffixes[] = {
        "host.docker.internal", "host.podman.internal",
        "host.lima.internal", ".host.docker.internal",
        ".host.podman.internal", ".host.lima.internal", NULL
    };
    size_t hlen = strlen(host);
    for (int i = 0; container_suffixes[i]; i++) {
        size_t slen = strlen(container_suffixes[i]);
        if (hlen >= slen && strcasecmp(host + hlen - slen, container_suffixes[i]) == 0) {
            result = true;
            goto done;
        }
    }

    /* Unqualified hostnames (no dots) are local by definition — Docker Compose
     * service names, /etc/hosts entries, mDNS — as is *.local. IPv6 literals have
     * no dots either, so a ':' in the host excludes them: a global IPv6 address is
     * not local. The port had no unqualified rule at all, so "http://ollama:11434"
     * on a Compose network was classified as a remote endpoint. */
    {
        bool dotted = strchr(host, '.') != NULL;
        bool colon = strchr(host, ':') != NULL;
        size_t n = strlen(host);
        if (!dotted && !colon) { result = true; goto done; }
        if (n >= 6 && strcasecmp(host + n - 6, ".local") == 0) { result = true; goto done; }
    }

    /* Check IP ranges */
    struct in_addr addr4;
    if (inet_pton(AF_INET, host, &addr4) == 1) {
        unsigned long ip = ntohl(addr4.s_addr);
        /* 127.0.0.0/8 — loopback */
        if ((ip & 0xFF000000) == 0x7F000000) { result = true; goto done; }
        /* 10.0.0.0/8 — RFC-1918 */
        if ((ip & 0xFF000000) == 0x0A000000) { result = true; goto done; }
        /* 172.16.0.0/12 — RFC-1918 */
        if ((ip & 0xFFF00000) == 0xAC100000) { result = true; goto done; }
        /* 192.168.0.0/16 — RFC-1918 */
        if ((ip & 0xFFFF0000) == 0xC0A80000) { result = true; goto done; }
        /* 169.254.0.0/16 — link-local */
        if ((ip & 0xFFFF0000) == 0xA9FE0000) { result = true; goto done; }
        /* 100.64.0.0/10 — Tailscale CGNAT (RFC 6598) */
        if ((ip & 0xFFC00000) == 0x64400000) { result = true; goto done; }
        /* 0.0.0.0/8 — current network */
        if ((ip & 0xFF000000) == 0x00000000) { result = true; goto done; }
    }

    /* Check IPv6 loopback and private */
    struct in6_addr addr6;
    if (inet_pton(AF_INET6, host, &addr6) == 1) {
        static const unsigned char loopback[16] =
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
        static const unsigned char ipv4_mapped_prefix[12] =
            {0,0,0,0,0,0,0,0,0,0,0xFF,0xFF};
        if (memcmp(&addr6, loopback, 16) == 0) { result = true; goto done; }
        /* IPv4-mapped IPv6 — extract embedded IPv4 and recheck */
        if (memcmp(&addr6, ipv4_mapped_prefix, 12) == 0) {
            struct in_addr embedded;
            memcpy(&embedded, ((const unsigned char *)&addr6) + 12, 4);
            unsigned long ip = ntohl(embedded.s_addr);
            if ((ip & 0xFF000000) == 0x7F000000) { result = true; goto done; }
            if ((ip & 0xFF000000) == 0x0A000000) { result = true; goto done; }
            if ((ip & 0xFFF00000) == 0xAC100000) { result = true; goto done; }
            if ((ip & 0xFFFF0000) == 0xC0A80000) { result = true; goto done; }
            if ((ip & 0xFFFF0000) == 0xA9FE0000) { result = true; goto done; }
            if ((ip & 0xFFC00000) == 0x64400000) { result = true; goto done; }
        }
        /* Unique local address (fc00::/7) */
        if (((const unsigned char *)&addr6)[0] & 0x02) { /* fec0::/10 not fc00::/7; check fd00::/8 */
            if (((const unsigned char *)&addr6)[0] == 0xfd) { result = true; goto done; }
        }
        /* Link-local (fe80::/10) */
        if (((const unsigned char *)&addr6)[0] == 0xfe &&
            (((const unsigned char *)&addr6)[1] & 0xc0) == 0x80) { result = true; goto done; }
    }

done:
    return result;
}

/* Infer provider name from a base URL by matching against known provider hosts.
 * Port of Python model_metadata._infer_provider_from_url().
 * Returns malloc'd provider name string, or NULL if unknown. Caller must free(). */
char *provider_infer_from_url(const char *base_url) {
    if (!base_url || !*base_url) return NULL;

    /* Normalize */
    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) return NULL;

    /* Add scheme if missing */
    char url_buf[1024];
    if (strstr(normalized, "://")) {
        snprintf(url_buf, sizeof(url_buf), "%s", normalized);
    } else {
        snprintf(url_buf, sizeof(url_buf), "https://%s", normalized);
    }
    free(normalized);

    /* Extract hostname from the URL */
    char *host = url_extract_hostname(url_buf);
    if (!host || !*host) {
        free(host);
        return NULL;
    }

    /* Lowercase the hostname for comparison */
    for (char *p = host; *p; p++) *p = (char)tolower((unsigned char)*p);

    /* Check each known provider's base_url hostname against our URL */
    char *result = NULL;
    for (int i = 0; PROVIDERS[i].provider_name; i++) {
        const char *prov_base_url = PROVIDERS[i].base_url;
        if (!prov_base_url || !*prov_base_url) continue;

        /* Extract hostname from provider's base_url */
        char *prov_host = url_extract_hostname(prov_base_url);
        if (!prov_host || !*prov_host) {
            free(prov_host);
            continue;
        }

        /* Lowercase the provider hostname */
        for (char *p = prov_host; *p; p++) *p = (char)tolower((unsigned char)*p);

        /* Check if provider hostname appears in our URL's host */
        if (strstr(host, prov_host) || strstr(prov_host, host)) {
            result = strdup(PROVIDERS[i].provider_name);
            free(prov_host);
            break;
        }
        free(prov_host);
    }

    /* Check OpenAI-compat aliases that may not be in PROVIDERS table */
    if (!result) {
        static const struct { const char *host_part; const char *provider; } aliases[] = {
            {"api.fireworks.ai", "fireworks"},
            {"opencode.ai", "opencode-go"},
            {"api.arcee.ai", "arcee"},
            {"api.minimax", "minimax"},
            {"xiaomimimo.com", "xiaomi"},
            {"api.gmi-serving.com", "gmi"},
            {"api.novita.ai", "novita"},
            {"tokenhub.tencentmaas.com", "tencent-tokenhub"},
            {"api.anthropic.com", "anthropic"},
            {"api.deepseek.com", "deepseek"},
            {"generativelanguage.googleapis.com", "gemini"},
            {"inference-api.nousresearch.com", "nous"},
            {"chatgpt.com", "openai"},
            {"localhost", "local"},
            {"127.0.0.1", "local"},
            {NULL, NULL}
        };
        for (int i = 0; aliases[i].host_part; i++) {
            if (strstr(host, aliases[i].host_part)) {
                result = strdup(aliases[i].provider);
                break;
            }
        }
    }

    free(host);
    return result;
}

/* Port of Python model_metadata.parse_context_limit_from_error().
 *
 * Returns the context limit quoted in a provider error, or -1 for None.
 *
 * The body used to be a keyword-window scan ("look 20 chars around 'max'/'limit'"), and
 * its own header admitted 7/10 with three documented misses: "max_model_len: 32768",
 * "limit of 65536 tokens exceeded" and "Requested 40000 tokens, limit 32768". A window
 * scan cannot be widened into correctness, so the ORDERED PATTERN LIST is ported here
 * instead -- one row per Python regex, in Python's order, through this tree's own regex
 * wrapper (lib/libregex). Group numbers are explicit because POSIX ERE has no (?:...):
 * every group Python marks non-capturing is capturing here, which shifts the numbering,
 * so each row records WHICH group carries the number.
 *
 * Python semantics preserved: the FIRST pattern that matches AND yields a plausible
 * window (1024..10_000_000 inclusive) wins; a match outside that range falls through to
 * the next pattern rather than to None.
 *
 * The output-cap guard stays first: an error talking ONLY about an output cap
 * ("maximum output tokens is 4096") must never be cached as the context window.
 */
static const struct { const char *re; int group; } PCL_PATTERNS[] = {
    /* max_model_len\s*(?:is\s*)?[:=(]?\s*(\d{4,})  -- vLLM "max_model_len 32768", "=32768", "(32768)", "is 32768" */
    { "max_model_len(\\s*is\\s*)?[:=(]?\\s*(\\d{4,})", 2 },
    /* maximum model length\s*(?:is\s*)?[:=(]?\s*(\d{4,}) */
    { "maximum model length(\\s*is\\s*)?[:=(]?\\s*(\\d{4,})", 2 },
    /* NOTE: nested groups inside an alternation -- Python's "(max(imum)?|limit)" --
     * SEGFAULT the tree's regex engine (lib/libregex/posix_regex.c): pattern
     * "(a(b)?|c)" compiles and then crashes in regex_search. The alternation is
     * therefore spelled out flat here, which changes only the group NUMBER, not
     * what the pattern accepts. */
    /* (?:max(?:imum)?|limit\s*(?:context\s*)?(?:length|size|window)?\s*(?:is|of|:)?\s*(\d{4,}) */
    { "(max|maximum|limit)\\s*(context\\s*)?(length|size|window)?\\s*(is|of|:)?\\s*(\\d{4,})", 5 },
    /* context\s*(?:length|size|window)\s*(?:is|of|:)?\s*(\d{4,}) */
    { "context\\s*(length|size|window)\\s*(is|of|:)?\\s*(\\d{4,})", 3 },
    /* (\d{4,})\s*(?:token)?\s*(?:context|limit) */
    { "(\\d{4,})\\s*(token)?\\s*(context|limit)", 1 },
    /* >\s*(\d{4,})\s*(?:max|limit|token) -- "250000 tokens > 200000 maximum" */
    { ">\\s*(\\d{4,})\\s*(max|limit|token)", 1 },
    /* (\d{4,})\s*(?:max(?:imum)?)\b -- "200000 maximum". The engine has no \b and
     * no [[:alnum:]], so the word boundary is the explicit class + end-of-string. */
    { "(\\d{4,})\\s*(max|maximum)([^A-Za-z0-9_]|$)", 1 },
    /* supports?\s+(?:only\s+)?up\s+to\s+(\d{4,}) -- Gemini "only supports up to 32768" */
    { "supports?\\s+(only\\s+)?up\\s+to\\s+(\\d{4,})", 2 },
    { NULL, 0 }
};

static hregex_t *g_pcl_compiled[sizeof PCL_PATTERNS / sizeof PCL_PATTERNS[0]];
static int g_pcl_ready = 0;

static void pcl_compile_all(void)
{
    if (g_pcl_ready) return;
    for (size_t k = 0; PCL_PATTERNS[k].re; k++)
        g_pcl_compiled[k] = regex_compile(PCL_PATTERNS[k].re, 0);
    g_pcl_ready = 1;
}

int parse_context_limit_from_error(const char *error_msg) {
    if (!error_msg || !*error_msg) return -1;

    char buf[8192];
    size_t len = strlen(error_msg);
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++)
        buf[i] = (char)tolower((unsigned char)error_msg[i]);
    buf[len] = '\0';

    int says_output = strstr(buf, "output limit") || strstr(buf, "output tokens") || strstr(buf, "output token");
    if (says_output && !strstr(buf, "context")) return -1;

    pcl_compile_all();
    for (size_t k = 0; PCL_PATTERNS[k].re; k++) {
        hregex_t *re = g_pcl_compiled[k];
        if (!re) continue;
        regex_match_t *m = regex_search(re, buf);
        if (!m) continue;
        long v = -1;
        if (m->matched && PCL_PATTERNS[k].group < REGEX_MAX_GROUPS && m->groups[PCL_PATTERNS[k].group])
            v = strtol(m->groups[PCL_PATTERNS[k].group], NULL, 10);
        regex_match_free(m);
        if (v >= 1024 && v <= 10000000) return (int)v;
    }
    return -1;
}

/* Port of Python model_metadata.parse_available_output_tokens_from_error().
 *
 * Available OUTPUT tokens from a "max_tokens too large" error, or -1 for None. Distinct
 * from "prompt too long" (which means compress): here input + requested_output exceeds
 * the window, so the fix is a smaller max_tokens for THIS call and the context length
 * must not be touched.
 *
 * Structure copied from Python, in Python's order:
 *   0. phrase-GROUP gate -- _PARSEABLE_OUTPUT_CAP_SIGNALS, where a group matches only
 *      when ALL of its phrases appear. "requested" alone is not enough.
 *   1. the nine direct-cap patterns, most specific first, each requiring value >= 1.
 *   2. OpenRouter/Nous parenthetical: maximum context length - text input - tool input.
 *   3. _completion_split_budget: (N in the messages; M in the completion) -> ctx - N.
 *   4. LM Studio / llama.cpp: window in TOKENS, prompt in CHARACTERS -> ctx - (chars+2)/3.
 *   5. SGLang: explicit window AND input.
 *   6. vLLM: window - input tokens; when max_tokens is the binding constraint ("at least
 *      N input tokens") the budget is DERIVED, so halve the requested cap instead of
 *      walking it down by the safety margin forever.
 *
 * Group numbers are explicit because POSIX ERE has no (?:...).
 */
static const char *const PAOC_SIGNALS[][4] = {
    { "max_tokens", "available_tokens", NULL },
    { "max_tokens", "available tokens", NULL },
    { "in the output", "maximum context length", NULL },
    { "maximum context length", "requested", "output tokens", NULL },
    { "maximum context length", "in the completion", NULL },
    { "maximum context length", "for the completion", NULL },
    { "range of max_tokens should be", NULL },
    { "exceeds model", "maximum output tokens", NULL },
    { "output limit", NULL },
    { "max_tokens", "maximum allowed number of output tokens", NULL },
    { "max_tokens is too large", "supports at most", NULL },
    { "tokens from the input messages", "tokens for the completion", NULL },
    { "limited to", NULL },
    { NULL, NULL, NULL, NULL }
};

static int paoc_any_group(const char *text)
{
    for (size_t g = 0; PAOC_SIGNALS[g][0]; g++) {
        int all = 1;
        for (size_t k = 0; PAOC_SIGNALS[g][k] && all; k++)
            if (!strstr(text, PAOC_SIGNALS[g][k])) all = 0;
        if (all) return 1;
    }
    return 0;
}

static const struct { const char *re; int group; } PAOC_PATTERNS[] = {
    /* exceeds model(?:'s)? maximum output tokens\s*\(?\s*(\d+)\s*\)? */
    { "exceeds model('s)? maximum output tokens\\s*\\(?\\s*(\\d+)\\s*\\)?", 2 },
    /* max_tokens\s*:\s*\d+\s*>\s*(\d+)\s*,?\s*which is the maximum allowed number of output tokens */
    { "max_tokens\\s*:\\s*[0-9]+\\s*>\\s*(\\d+)\\s*,?\\s*which is the maximum allowed number of output tokens", 1 },
    /* range of max_tokens should be\s*\[\s*\d+\s*,\s*(\d+)\s*\] */
    { "range of max_tokens should be\\s*\\[\\s*[0-9]+\\s*,\\s*(\\d+)\\s*\\]", 1 },
    /* available_tokens[:\s]+(\d+) */
    { "available_tokens[:\\s]+(\\d+)", 1 },
    /* available\s+tokens[:\s]+(\d+) */
    { "available\\s+tokens[:\\s]+(\\d+)", 1 },
    /* output limit (?:of|is)\s*(\d+)  -- Switchyard */
    { "output limit (of|is)\\s*(\\d+)", 2 },
    /* supports at most\s+(\d+)\s*(?:completion\s+)?tokens  -- Azure OpenAI */
    { "supports at most\\s+(\\d+)\\s*(completion\\s+)?tokens", 1 },
    /* (?:max_tokens|max_completion_tokens) is limited to\s*(\d+)  -- Scaleway */
    { "(max_tokens|max_completion_tokens) is limited to\\s*(\\d+)", 2 },
    /* =\s*(\d+)\s*$ */
    { "=\\s*(\\d+)\\s*$", 1 },
    { NULL, 0 }
};

static hregex_t *g_paoc[16];
static hregex_t *g_paoc_ctx, *g_paoc_parts, *g_paoc_split, *g_paoc_ctx_tok,
                *g_paoc_chars, *g_paoc_sg_ctx, *g_paoc_sg_in, *g_paoc_vllm_in, *g_paoc_req_out;
static int g_paoc_ready = 0;

static void paoc_compile_all(void)
{
    if (g_paoc_ready) return;
    size_t k = 0;
    for (; PAOC_PATTERNS[k].re && k < 15; k++) g_paoc[k] = regex_compile(PAOC_PATTERNS[k].re, 0);
    g_paoc_ctx      = regex_compile("maximum context length is (\\d+)", 0);
    g_paoc_parts    = regex_compile("\\((\\d+)\\s+of text input,\\s*(\\d+)\\s+of tool input,\\s*(\\d+)\\s+in the output\\)", 0);
    /* _COMPLETION_SPLIT_RE: \((d+)\s+(?:tokens\s+)?in (the messages|your prompt|the prompt)\s*[;,]\s*
     *                      (d+)\s+(?:tokens\s+)?(?:in|for) the completion\) */
    g_paoc_split    = regex_compile("\\((\\d+)\\s+(tokens\\s+)?in (the messages|your prompt|the prompt)\\s*[;,]\\s*(\\d+)\\s+(tokens\\s+)?(in|for) the completion\\)", 0);
    g_paoc_ctx_tok  = regex_compile("maximum context length is (\\d+)\\s*token", 0);
    g_paoc_chars    = regex_compile("prompt contains (\\d+)\\s*character", 0);
    g_paoc_sg_ctx   = regex_compile("maximum context length of (\\d+)\\s*token", 0);
    g_paoc_sg_in    = regex_compile("(\\d+)\\s*tokens from the input messages", 0);
    g_paoc_vllm_in  = regex_compile("prompt contains (at least )?(\\d+)\\s*input tokens", 0);
    g_paoc_req_out  = regex_compile("requested (\\d+)\\s*output tokens", 0);
    g_paoc_ready = 1;
}

/* First group of the first match, or -1. */
static long paoc_num(hregex_t *re, const char *txt, int group)
{
    if (!re) return -1;
    regex_match_t *m = regex_search(re, txt);
    long v = -1;
    if (m && m->matched && group >= 0 && group < REGEX_MAX_GROUPS && m->groups[group])
        v = strtol(m->groups[group], NULL, 10);
    if (m) regex_match_free(m);
    return v;
}

int parse_available_output_tokens_from_error(const char *error_msg) {
    if (!error_msg || !*error_msg) return -1;

    char buf[8192];
    size_t len = strlen(error_msg);
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; i++)
        buf[i] = (char)tolower((unsigned char)error_msg[i]);
    buf[len] = '\0';

    if (!paoc_any_group(buf)) return -1;

    paoc_compile_all();
    for (size_t k = 0; PAOC_PATTERNS[k].re; k++) {
        long v = paoc_num(g_paoc[k], buf, PAOC_PATTERNS[k].group);
        if (v >= 1) return (int)v;
    }

    /* 2. OpenRouter/Nous: ctx - text input - tool input. */
    {
        long ctx = paoc_num(g_paoc_ctx, buf, 1);
        regex_match_t *m = g_paoc_parts ? regex_search(g_paoc_parts, buf) : NULL;
        if (ctx >= 0 && m && m->matched && m->groups[1] && m->groups[2]) {
            long avail = ctx - strtol(m->groups[1], NULL, 10) - strtol(m->groups[2], NULL, 10);
            regex_match_free(m);
            if (avail >= 1) return (int)avail;
        } else if (m) {
            regex_match_free(m);
        }
    }

    /* 3. _completion_split_budget: ctx - messages. */
    {
        long ctx = paoc_num(g_paoc_ctx, buf, 1);
        long msg = paoc_num(g_paoc_split, buf, 1);
        if (ctx >= 0 && msg >= 0) {
            long avail = ctx - msg;
            if (avail >= 1) return (int)avail;
        }
    }

    /* 4. LM Studio / llama.cpp: window in tokens, prompt in CHARACTERS. */
    {
        long ctx_tok = paoc_num(g_paoc_ctx_tok, buf, 1);
        long chars = paoc_num(g_paoc_chars, buf, 1);
        if (ctx_tok >= 0 && chars >= 0) {
            long avail = ctx_tok - (chars + 2) / 3;
            if (avail >= 1) return (int)avail;
        }
    }

    /* 5. SGLang: explicit window and input. */
    {
        long win = paoc_num(g_paoc_sg_ctx, buf, 1);
        long in = paoc_num(g_paoc_sg_in, buf, 1);
        if (win >= 0 && in >= 0 && win - in >= 1) return (int)(win - in);
    }

    /* 6. vLLM: window - input tokens, with the "at least" halving rule. */
    {
        long ctx_tok = paoc_num(g_paoc_ctx_tok, buf, 1);
        regex_match_t *m = g_paoc_vllm_in ? regex_search(g_paoc_vllm_in, buf) : NULL;
        if (ctx_tok >= 0 && m && m->matched && m->groups[2]) {
            long in = strtol(m->groups[2], NULL, 10);
            int at_least = m->groups[1] != NULL;
            regex_match_free(m);
            long avail = ctx_tok - in;
            if (at_least && strstr(buf, "at least")) {
                long req = paoc_num(g_paoc_req_out, buf, 1);
                if (req >= 0 && avail >= req - 1) {
                    long half = req / 2;
                    return (int)(half < 1 ? 1 : half);
                }
            }
            if (avail >= 1) return (int)avail;
        } else if (m) {
            regex_match_free(m);
        }
    }
    return -1;
}

/* ---- model_id_matches ---- */
/* Port of Python model_metadata._model_id_matches(). */
/* PoP: model_id_matches @ agent/model_metadata.py:_model_id_matches */
bool model_id_matches__alt(const char *candidate_id, const char *lookup_model) {
    if (!candidate_id || !lookup_model) return false;

    /* Exact match */
    if (strcmp(candidate_id, lookup_model) == 0) return true;

    /* Slug match: part after last '/' equals lookup_model */
    const char *slash = strrchr(candidate_id, '/');
    if (slash) {
        const char *slug = slash + 1;
        if (strcmp(slug, lookup_model) == 0) return true;
    }

    return false;
}

/* ---- provider_model_suggests_kimi ---- */
/* Port of Python model_metadata._model_name_suggests_kimi(). */
bool provider_model_suggests_kimi(const char *model) {
    if (!model) return false;

    /* Case-insensitive check */
    size_t len = strlen(model);
    char *lower = malloc(len + 1);
    if (!lower) return false;
    for (size_t i = 0; i < len; i++) {
        lower[i] = tolower((unsigned char)model[i]);
    }
    lower[len] = '\0';

    /* Check for 'kimi' prefix or 'moonshot' substring */
    bool result = (strncmp(lower, "kimi", 4) == 0) || (strstr(lower, "moonshot") != NULL);

    free(lower);
    return result;
}

/* ---- provider_model_suggests_minimax_m3 ---- */
/* Port of Python model_metadata._model_name_suggests_minimax_m3(). */
bool provider_model_suggests_minimax_m3(const char *model) {
    if (!model) return false;
    /* Case-insensitive check for "minimax-m3" substring */
    size_t len = strlen(model);
    /* Quick check: must be at least 10 chars to contain "minimax-m3" */
    if (len < 10) return false;
    char *lower = malloc(len + 1);
    if (!lower) return false;
    for (size_t i = 0; i < len; i++)
        lower[i] = tolower((unsigned char)model[i]);
    lower[len] = '\0';
    bool result = (strstr(lower, "minimax-m3") != NULL);
    free(lower);
    return result;
}

/* ---- provider_normalize_model_version ---- */
/* Port of Python model_metadata._normalize_model_version(). */
/* PoP: provider_normalize_model_version @ agent/model_metadata.py:_normalize_model_version */
char *provider_normalize_model_version(const char *model) {
    if (!model) return NULL;

    size_t len = strlen(model);
    char *result = malloc(len + 1);
    if (!result) return NULL;

    for (size_t i = 0; i < len; i++) {
        result[i] = (model[i] == '.') ? '-' : model[i];
    }
    result[len] = '\0';

    return result;
}

/* ---- grok_supports_reasoning_effort (name parity) ---- */
/* Port of Python model_metadata.grok_supports_reasoning_effort(). */
/* PoP: grok_supports_reasoning_effort @ agent/model_metadata.py:grok_supports_reasoning_effort */
bool grok_supports_reasoning_effort(const char *model) {
    if (!model) return false;
    while (*model == ' ' || *model == '	' || *model == 10 || *model == 13 || *model == 11 || *model == 12) model++;
    size_t len = strlen(model);
    while (len > 0 && (model[len-1] == ' ' || model[len-1] == '	' || model[len-1] == 10 || model[len-1] == 13 || model[len-1] == 11 || model[len-1] == 12)) len--;
    char *lower = malloc(len + 1);
    if (!lower) return false;
    for (size_t i = 0; i < len; i++)
        lower[i] = tolower((unsigned char)model[i]);
    lower[len] = '\0';
    /* Strip aggregator prefix after last '/' */
    const char *name = lower;
    const char *slash = strrchr(lower, '/');
    if (slash) name = slash + 1;
    /* Check against known capable prefixes */
    const char *prefixes[] = {"grok-3-mini", "grok-4.20-multi-agent", "grok-4.3", "grok-4.5", "grok-4.6", NULL};
    bool result = false;
    for (int i = 0; prefixes[i]; i++) {
        if (strncmp(name, prefixes[i], strlen(prefixes[i])) == 0) {
            result = true;
            break;
        }
    }
    free(lower);
    return result;
}

/* ---- is_openrouter_base_url ---- */
/* Port of Python model_metadata._is_openrouter_base_url().
 * Checks if URL contains "openrouter.ai". */
/* PoP: is_openrouter_base_url @ utils/urls.py:base_url_host_matches */
/* True when the URL's HOST is openrouter.ai or a subdomain of it.
 *
 * Python's docstring names this exact bug: "Safer than `domain in base_url`
 * (`evil.com/moonshot.ai` / `moonshot.ai.evil` must not match)." The port was
 * strstr(base_url, "openrouter.ai"), so "https://evil.com/openrouter.ai" read as
 * OpenRouter and "https://openrouter.ai.evil.com" did too -- an attacker-controlled
 * host could be mistaken for the provider, and a genuine OpenRouter URL with a path
 * mentioning the domain was fine only by luck. */
static void pm_trim_normalize(char *dst, size_t cap, const char *src) {
    if (!cap) return;
    if (!src) { dst[0] = '\0'; return; }
    while (*src == ' ' || *src == '\t' || *src == '\n' || *src == '\r') src++;
    size_t n = strlen(src);
    while (n && (src[n - 1] == ' ' || src[n - 1] == '\t' || src[n - 1] == '\n' ||
                 src[n - 1] == '\r' || src[n - 1] == '/'))
        n--;
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

bool is_openrouter_base_url(const char *base_url) {
    char norm[1024];
    pm_trim_normalize(norm, sizeof norm, base_url);
    if (!norm[0]) return false;
    char url[1100];
    if (strstr(norm, "://")) snprintf(url, sizeof url, "%s", norm);
    else snprintf(url, sizeof url, "http://%s", norm);
    char *host = url_extract_hostname(url);
    if (!host || !*host) { free(host); return false; }
    char *l = strdup(host);
    free(host);
    if (!l) return false;
    for (char *c = l; *c; c++) *c = (char)tolower((unsigned char)*c);
    size_t n = strlen(l);
    while (n && l[n - 1] == '.') l[--n] = '\0';
    bool r = strcmp(l, "openrouter.ai") == 0;
    if (!r) {
        const char *suffix = ".openrouter.ai";
        size_t sn = strlen(suffix);
        r = n > sn && strcmp(l + n - sn, suffix) == 0;
    }
    free(l);
    return r;
}

/* ---- is_custom_endpoint ---- */
/* Port of Python model_metadata._is_custom_endpoint().
 * normalize -> non-empty -> host is not OpenRouter. */
/* PoP: is_custom_endpoint @ agent/model_metadata.py:_is_custom_endpoint */
bool is_custom_endpoint(const char *base_url) {
    char norm[1024];
    pm_trim_normalize(norm, sizeof norm, base_url);
    if (!norm[0]) return false;
    return !is_openrouter_base_url(norm);
}

/* ---- provider_is_known_base_url ---- */
/* Port of Python model_metadata._is_known_provider_base_url().
 * Wraps provider_infer_from_url(). */
bool provider_is_known_base_url(const char *base_url) {
    char *provider = provider_infer_from_url(base_url);
    if (provider) {
        free(provider);
        return true;
    }
    return false;
}

/* ---- provider_auth_headers ---- */
/* Port of Python model_metadata._auth_headers().
 * Returns json_t dict {Authorization: Bearer <key>} or NULL if key empty. */
/* PoP: provider_auth_headers @ agent/model_metadata.py:_auth_headers */
json_t *provider_auth_headers(const char *api_key) {
    if (!api_key) return NULL;
    while (*api_key == ' ' || *api_key == '\t') api_key++;
    if (!*api_key) return NULL;
    json_t *obj = json_object();
    if (!obj) return NULL;
    size_t klen = strlen(api_key);
    char *bearer = malloc(klen + 8);
    if (!bearer) { json_free(obj); return NULL; }
    memcpy(bearer, "Bearer ", sizeof("Bearer ") - 1);
    memcpy(bearer + 7, api_key, klen + 1);
    json_set(obj, "Authorization", json_string(bearer));
    free(bearer);
    return obj;
}

/* ---- coerce_reasonable_int ---- */
/* Port of Python model_metadata._coerce_reasonable_int().
 * Converts string to int, checks range [minimum, maximum].
 * Returns -1 on failure (overflow, non-numeric, out of range). */
/* PoP: coerce_reasonable_int @ agent/model_metadata.py:_coerce_reasonable_int */
int coerce_reasonable_int(const char *value, int minimum, int maximum) {
    if (!value) return -1;

    /* Python: int(value.strip().replace(",", "")) inside try/except.
     * int() on a STRING accepts surrounding whitespace, an optional sign, decimal
     * digits, and SINGLE underscores BETWEEN digits ("1_024" is 1024, "_1024" and
     * "1024_" are not). The old body skipped only leading spaces/tabs, kept
     * trailing "\n"/"\r" as a parse error, and rejected every underscore -- all
     * three are visible differences for a provider that pretty-prints numbers. */
    #define CR_WS(c) ((c) == ' ' || (c) == '\t' || (c) == '\n' || (c) == '\r' || (c) == '\f' || (c) == '\v')
    const char *st = value;
    while (*st && CR_WS(*st)) st++;
    size_t n = strlen(st);
    while (n > 0 && CR_WS(st[n - 1])) n--;
    if (n == 0) return -1;

    char *buf = (char *)malloc(n + 1);
    if (!buf) return -1;
    size_t j = 0;
    for (size_t i = 0; i < n; i++) {            /* strip() then replace(",", "") */
        if (st[i] != ',') buf[j++] = st[i];
    }
    buf[j] = '\0';

    size_t blen = j;
    if (blen == 0) { free(buf); return -1; }
    size_t k = 0;
    if (buf[k] == '+' || buf[k] == '-') k++;
    int prev_digit = 0, digits = 0;
    for (; k < blen; k++) {
        unsigned char c = (unsigned char)buf[k];
        if (c >= '0' && c <= '9') { prev_digit = 1; digits++; continue; }
        if (c == '_') {
            /* allowed only between digits: previous char a digit AND next char a digit */
            if (!prev_digit || k + 1 >= blen || !(buf[k + 1] >= '0' && buf[k + 1] <= '9')) {
                free(buf);
                return -1;
            }
            prev_digit = 0;
            continue;
        }
        free(buf);
        return -1;                               /* int() would raise ValueError */
    }
    if (!digits) { free(buf); return -1; }

    char *clean = (char *)malloc(blen + 1);
    if (!clean) { free(buf); return -1; }
    size_t m = 0;
    for (size_t i = 0; i < blen; i++)
        if (buf[i] != '_') clean[m++] = buf[i];
    clean[m] = '\0';
    free(buf);

    char *endptr = NULL;
    errno = 0;
    long val = strtol(clean, &endptr, 10);
    bool ok = (endptr && *endptr == '\0' && errno == 0);
    free(clean);
    if (!ok) return -1;
    if (val < (long)minimum || val > (long)maximum) return -1;
    return (int)val;
    #undef CR_WS
}

/* ---- estimate_tokens_rough ---- */
/* Port of Python model_metadata.estimate_tokens_rough().
 * Rough token estimate using ceiling division: (len + 3) / 4. */
/* ---- CPython-compatible repr of a JSON value ----
 * The message-token estimate is taken over str(dict), so the REPR ITSELF is part of the contract:
 * single quotes unless the string contains ' and not " (then double), True/False/None, "{'k': v}".
 * Built as a growable buffer; caller frees. Floats are emitted via %r-equivalent (shortest round-trip
 * is not reproduced exactly -- see the KNOWN LIMIT note below). */
typedef struct { char *buf; size_t len, cap; } cpy_sb_t;
static void cpy_sb_put(cpy_sb_t *sb, const char *s, size_t n) {
    if (sb->len + n + 1 > sb->cap) {
        size_t nc = sb->cap ? sb->cap * 2 : 64;
        while (nc < sb->len + n + 1) nc *= 2;
        char *g = realloc(sb->buf, nc);
        if (!g) return;
        sb->buf = g; sb->cap = nc;
    }
    memcpy(sb->buf + sb->len, s, n); sb->len += n; sb->buf[sb->len] = 0;
}
static void cpy_sb_puts(cpy_sb_t *sb, const char *s) { cpy_sb_put(sb, s, strlen(s)); }
static void cpy_repr_str(cpy_sb_t *sb, const char *s) {
    size_t n = strlen(s);
    char quote = '\'';
    if (strchr(s, '\'') && !strchr(s, '"')) quote = '"';
    cpy_sb_put(sb, &quote, 1);
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == (unsigned char)quote || c == '\\') { cpy_sb_put(sb, "\\", 1); cpy_sb_put(sb, (const char *)&c, 1); }
        else if (c == '\n') cpy_sb_puts(sb, "\\n");
        else if (c == '\r') cpy_sb_puts(sb, "\\r");
        else if (c == '\t') cpy_sb_puts(sb, "\\t");
        else if (c < 0x20) { char tmp[8]; snprintf(tmp, sizeof tmp, "\\x%02x", c); cpy_sb_puts(sb, tmp); }
        else cpy_sb_put(sb, (const char *)&c, 1);
    }
    cpy_sb_put(sb, &quote, 1);
}
static void cpy_repr_val(cpy_sb_t *sb, const json_t *v);
static void cpy_repr_val(cpy_sb_t *sb, const json_t *v) {
    if (!v) { cpy_sb_puts(sb, "None"); return; }
    switch (v->type) {
    case JSON_NULL: cpy_sb_puts(sb, "None"); break;
    case JSON_BOOL: cpy_sb_puts(sb, v->bool_val ? "True" : "False"); break;
    case JSON_NUMBER: {
        double d = v->num_val;
        char tmp[64];
        if (d == (double)(long long)d) snprintf(tmp, sizeof tmp, "%lld", (long long)d);
        else snprintf(tmp, sizeof tmp, "%.17g", d);
        cpy_sb_puts(sb, tmp);
        break; }
    case JSON_STRING: cpy_repr_str(sb, v->str_val ? v->str_val : ""); break;
    case JSON_ARRAY:
        cpy_sb_put(sb, "[", 1);
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) cpy_sb_puts(sb, ", ");
            cpy_repr_val(sb, v->c.items[i]);
        }
        cpy_sb_put(sb, "]", 1);
        break;
    case JSON_OBJECT:
        cpy_sb_put(sb, "{", 1);
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) cpy_sb_puts(sb, ", ");
            const char *k = v->c.keys ? v->c.keys[i] : "";
            cpy_repr_str(sb, k ? k : "");
            cpy_sb_puts(sb, ": ");
            cpy_repr_val(sb, v->c.items[i]);
        }
        cpy_sb_put(sb, "}", 1);
        break;
    default: cpy_sb_puts(sb, "None"); break;
    }
}
char *cpy_repr_json(const json_t *v) {
    cpy_sb_t sb; sb.buf = NULL; sb.len = 0; sb.cap = 0;
    cpy_sb_put(&sb, "", 0);
    if (!sb.buf) return NULL;
    cpy_repr_val(&sb, v);
    return sb.buf;
}

/* PoP: estimate_tokens_rough @ agent/model_metadata.py:estimate_tokens_rough */
int estimate_tokens_rough(const char *text) {
    if (!text) return 0;
    size_t len = strlen(text);
    return (int)((len + 3) / 4);
}

/* ---- resolve_requests_verify ---- */
/* Port of Python model_metadata._resolve_requests_verify().
 * Returns 1 for verify, 0 for skip verify, -1 for custom CA path. */
/* PoP: resolve_requests_verify @ agent/model_metadata.py:_resolve_requests_verify */
int resolve_requests_verify(void) {
    const char *value = getenv("HERMES_VERIFY_SSL");
    if (!value || !*value) return 1; /* Default: verify */
    /* Lowercase the value for comparison */
    size_t len = strlen(value);
    char *lower = malloc(len + 1);
    if (!lower) return 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = tolower((unsigned char)value[i]);
    lower[len] = '\0';
    int result;
    if (strcmp(lower, "0") == 0 || strcmp(lower, "false") == 0 ||
        strcmp(lower, "no") == 0 || strcmp(lower, "off") == 0) {
        result = 0;
    } else if (strcmp(lower, "1") == 0 || strcmp(lower, "true") == 0 ||
               strcmp(lower, "yes") == 0 || strcmp(lower, "on") == 0) {
        result = 1;
    } else {
        result = -1; /* Custom CA bundle path */
    }
    free(lower);
    return result;
}

/* ---- provider_requests_verify_path ---- */
/* Return the custom CA bundle path from HERMES_VERIFY_SSL, or NULL if
 * the env var is a boolean keyword or not set. */
const char *provider_requests_verify_path(void) {
    if (resolve_requests_verify() != -1) return NULL;
    return getenv("HERMES_VERIFY_SSL");
}

/* ---- extract_first_int ---- */
/* Port of Python model_metadata._extract_first_int().
 * Iterates nested JSON objects looking for keys in the NULL-terminated
 * keys array. Returns the first matching coerced int value, or -1. */
/* PoP: extract_first_int @ agent/model_metadata.py:_extract_first_int */
int extract_first_int(const json_t *payload, const char **keys) {
    if (!payload || !keys) return -1;
    if (payload->type == JSON_OBJECT) {
        for (size_t i = 0; i < payload->c.count; i++) {
            const char *key = payload->c.keys ? payload->c.keys[i] : "";
            if (!key) continue;
            size_t klen = strlen(key);
            char *klower = malloc(klen + 1);
            if (!klower) continue;
            for (size_t j = 0; j < klen; j++)
                klower[j] = tolower((unsigned char)key[j]);
            klower[klen] = '\0';
            for (int k = 0; keys[k]; k++) {
                if (strcmp(klower, keys[k]) == 0) {
                    json_t *val = payload->c.items[i];
                    int result = -1;
                    if (val->type == JSON_NUMBER) {
                        int n = (int)val->num_val;
                        if (n >= 1024 && n <= 10000000) result = n;
                    } else if (val->type == JSON_STRING) {
                        int n = coerce_reasonable_int(val->str_val, 1024, 10000000);
                        if (n >= 1024) result = n;
                    }
                    free(klower);
                    if (result >= 0) return result;
                    goto next_key_fi;
                }
            }
            /* Recursively check nested objects — Port of Python model_metadata._iter_nested_dicts() */
            /* AG26: Port of Python agent/model_metadata.py:_iter_nested_dicts().
                         * That generator yields the dict, then recurses each VALUE in order, and for a
                         * list recurses each ITEM -- so {"list": [{"context_length": 65536}]} is reachable.
                         * Only objects were descended into before, so anything inside an array was
                         * invisible to this walk. */
                        json_t *child = payload->c.items[i];
                        if (child && child->type == JSON_OBJECT) {
                            int n = extract_first_int(child, keys);
                            free(klower);
                            if (n >= 0) return n;
                        } else if (child && child->type == JSON_ARRAY) {
                            size_t cnt = json_len(child);
                            int found = -1;
                            for (size_t a = 0; a < cnt && found < 0; a++) {
                                json_t *el = json_get(child, a);
                                if (el && (el->type == JSON_OBJECT || el->type == JSON_ARRAY))
                                    found = extract_first_int(el, keys);
                            }
                            free(klower);
                            if (found >= 0) return found;
                        } else {
                            free(klower);
                        }
            next_key_fi:;
        }
    }
    return -1;
}

/* ---- extract_context_length ---- */
/* Port of Python model_metadata._extract_context_length().
 * Delegates to extract_first_int with context-length keys. */
/* PoP: extract_context_length @ agent/model_metadata.py:_extract_context_length */
int extract_context_length(const json_t *payload) {
    const char *keys[] = {
        "context_length", "context_window", "context_size",
        "max_context_length", "max_position_embeddings", "max_model_len",
        "max_input_tokens", "max_sequence_length", "max_seq_len",
        "n_ctx_train", "n_ctx", "ctx_size", NULL
    };
    return extract_first_int(payload, keys);
}

/* ---- extract_max_completion_tokens ---- */
/* Port of Python model_metadata._extract_max_completion_tokens().
 * Delegates to extract_first_int with max-completion keys. */
/* PoP: extract_max_completion_tokens @ agent/model_metadata.py:_extract_max_completion_tokens */
int extract_max_completion_tokens(const json_t *payload) {
    const char *keys[] = {
        "max_completion_tokens", "max_output_tokens", "max_tokens", NULL
    };
    return extract_first_int(payload, keys);
}
/* ---- provider_extract_pricing ---- */
/* Port of Python agent/model_metadata.py:_extract_pricing().
 *
 * Python, in order:
 *   1. Novita: if payload has any of input_token_price_per_m /
 *      output_token_price_per_m (not None) -> per-token strings, scaled
 *      v / 10_000 / 1_000_000 (TWO successive divisions -- not /1e10).
 *   2. DeepInfra: payload.metadata.pricing (a dict with any of input_tokens /
 *      output_tokens / cache_read_tokens) -> per-token strings, v / 1_000_000.
 *   3. Alias walk: for EVERY dict in DFS order (dict, then its values, arrays
 *      recursed), lowercase its keys; for each alias group in order take the
 *      FIRST alias present whose value is neither None nor "" and copy the VALUE
 *      AS-IS; if anything matched, return _normalize_token_rates(pricing, unit).
 *
 * The previous body diverged five ways: no DeepInfra branch; no cache_write_1h
 * group; a TWO-LEVEL walk instead of a DFS (a deeper pricing block was never
 * seen); numbers were stringified with "%.12g" here (Python leaves the value
 * alone and only _normalize_token_rates may stringify); and non-string/number
 * values were dropped (Python keeps them -- float(True) is 1.0).
 */
static const char *const PET_RATE_FIELDS[] = {
    "prompt", "completion", "cache_read", "cache_write", "cache_write_1h", NULL
};
static const char *const PET_ALIASES[][6] = {
    { "prompt",         "input",           "input_cost_per_token",    "prompt_token_cost",        NULL, NULL },
    { "completion",     "output",          "output_cost_per_token",   "completion_token_cost",    NULL, NULL },
    { "request",        "request_cost",    NULL, NULL, NULL, NULL },
    { "cache_read",     "cached_prompt",   "input_cache_read",        "cache_read_cost_per_token", NULL, NULL },
    { "cache_write",    "cache_creation",  "input_cache_write",       "cache_write_cost_per_token", NULL, NULL },
    { "cache_write_1h", "input_cache_write_1h", NULL, NULL, NULL, NULL },
};

/* Python: str(scale(float(value))) -- the value goes through float() first, so a
 * numeric STRING works too. Returns 0 when float() would raise. */
static int pet_float(const json_t *v, double *out) {
    if (!v) return 0;
    switch (v->type) {
    case JSON_NUMBER: *out = v->num_val; return 1;
    case JSON_BOOL:   *out = v->bool_val ? 1.0 : 0.0; return 1;
    case JSON_STRING: return py_float_parse(v, out);
    default:          return 0;
    }
}

static void pet_set_scaled(json_t *dst, const char *target, double v) {
    char buf[64];
    py_float_str(v, buf, sizeof buf);
    json_set(dst, target, json_string(buf));
}

/* _iter_nested_dicts as a collection: dict -> yield, then values in order; array -> items. */
static void pet_collect_dicts(const json_t *node, json_t ***out, size_t *n, size_t *cap) {
    if (!node) return;
    if (node->type == JSON_OBJECT) {
        if (*n == *cap) {
            size_t nc = *cap ? *cap * 2 : 16;
            json_t **nv = (json_t **)realloc(*out, nc * sizeof *nv);
            if (!nv) return;
            *out = nv; *cap = nc;
        }
        (*out)[(*n)++] = (json_t *)node;
        size_t cnt = json_object_size(node);
        for (size_t i = 0; i < cnt; i++) pet_collect_dicts(json_object_get_at(node, i), out, n, cap);
    } else if (node->type == JSON_ARRAY) {
        size_t cnt = json_len(node);
        for (size_t i = 0; i < cnt; i++) pet_collect_dicts(json_get(node, i), out, n, cap);
    }
}

/* The value at the FIRST key of `mapping` whose lowercased name equals `alias`. */
static json_t *pet_lookup(const json_t *mapping, const char *alias) {
    size_t cnt = json_object_size(mapping);
    for (size_t i = 0; i < cnt; i++) {
        const char *k = json_object_get_key_at(mapping, i);
        if (!k) continue;
        size_t kl = strlen(k), al = strlen(alias);
        if (kl != al) continue;
        size_t j = 0;
        for (; j < kl; j++)
            if (tolower((unsigned char)k[j]) != alias[j]) break;
        if (j == kl) return json_object_get_at(mapping, i);
    }
    return NULL;
}

json_t *provider_extract_pricing(const json_t *payload) {
    if (!payload || payload->type != JSON_OBJECT) return NULL;

    /* 1. Novita ($ per million, in 1/10_000 units) -> per token. */
    {
        static const char *const nk[] = { "input_token_price_per_m", "output_token_price_per_m" };
        static const char *const nt[] = { "prompt", "completion" };
        int present = 0;
        for (int i = 0; i < 2; i++) {
            json_t *v = pet_lookup(payload, nk[i]);
            if (v && v->type != JSON_NULL) present = 1;
        }
        if (present) {
            json_t *pricing = json_object();
            for (int i = 0; i < 2; i++) {
                json_t *v = pet_lookup(payload, nk[i]);
                if (!v || v->type == JSON_NULL) continue;
                double d;
                if (!pet_float(v, &d)) { json_free(pricing); return NULL; }  /* float() raises */
                pet_set_scaled(pricing, nt[i], d / 10000.0 / 1000000.0);
            }
            return pricing;
        }
    }

    /* 2. DeepInfra: metadata.pricing in $/MTok -> per token. */
    {
        json_t *meta = pet_lookup(payload, "metadata");
        json_t *dp = (meta && meta->type == JSON_OBJECT) ? pet_lookup(meta, "pricing") : NULL;
        if (dp && dp->type == JSON_OBJECT) {
            static const char *const dk[] = { "input_tokens", "output_tokens", "cache_read_tokens" };
            static const char *const dt[] = { "prompt", "completion", "cache_read" };
            int any = 0;
            for (int i = 0; i < 3; i++) if (pet_lookup(dp, dk[i])) any = 1;
            if (any) {
                json_t *pricing = json_object();
                for (int i = 0; i < 3; i++) {
                    json_t *v = pet_lookup(dp, dk[i]);
                    if (!v || v->type == JSON_NULL) continue;
                    double d;
                    if (!pet_float(v, &d)) { json_free(pricing); return NULL; }
                    pet_set_scaled(pricing, dt[i], d / 1000000.0);
                }
                return pricing;
            }
        }
    }

    /* 3. Alias walk in DFS order; first matching mapping wins. */
    json_t **dicts = NULL;
    size_t nd = 0, cap = 0;
    pet_collect_dicts(payload, &dicts, &nd, &cap);
    json_t *result = NULL;
    for (size_t d = 0; d < nd && !result; d++) {
        json_t *mapping = dicts[d];
        json_t *pricing = json_object();
        int found = 0;
        for (size_t g = 0; PET_ALIASES[g][0]; g++) {
            /* Index 0 is the target name itself: Python's alias tuples start with
             * it ("prompt": ("prompt", "input", ...)), so skipping it made a plain
             * {"prompt": 0.001} payload match NOTHING. */
            for (int a = 0; PET_ALIASES[g][a]; a++) {
                json_t *v = pet_lookup(mapping, PET_ALIASES[g][a]);
                if (!v) continue;
                if (v->type == JSON_NULL) continue;
                if (v->type == JSON_STRING && (!v->str_val || !*v->str_val)) continue;
                json_set(pricing, PET_ALIASES[g][0], json_copy(v));   /* VALUE AS-IS */
                found = 1;
                break;
            }
        }
        if (found) {
            json_t *unit = pet_lookup(mapping, "unit");
            result = mm_normalize_token_rates(pricing, unit);
            if (result != pricing) json_free(pricing);
        } else {
            json_free(pricing);
        }
    }
    free(dicts);
    return result;
}


/* ---- estimate_count_image_tokens ---- */
/* Port of Python model_metadata._count_image_tokens().
 * Counts image-like content parts in a message JSON object. */
int estimate_count_image_tokens(const json_t *msg, int cost_per_image) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    int count = 0;

    /* Check content array for type=image|image_url|input_image */
    json_t *content = json_obj_get(msg, "content");
    if (content && content->type == JSON_ARRAY) {
        for (size_t i = 0; i < content->c.count; i++) {
            json_t *part = content->c.items[i];
            if (!part || part->type != JSON_OBJECT) continue;
            const char *ptype = json_get_str(part, "type", "");
            if (strcmp(ptype, "image") == 0 || strcmp(ptype, "image_url") == 0 ||
                strcmp(ptype, "input_image") == 0) {
                count++;
            }
        }
    }

    /* Check _anthropic_content_blocks for type=image */
    json_t *stashed = json_obj_get(msg, "_anthropic_content_blocks");
    if (stashed && stashed->type == JSON_ARRAY) {
        for (size_t i = 0; i < stashed->c.count; i++) {
            json_t *part = stashed->c.items[i];
            if (part && part->type == JSON_OBJECT) {
                const char *ptype = json_get_str(part, "type", "");
                if (strcmp(ptype, "image") == 0) count++;
            }
        }
    }

    /* Check _multimodal content */
    if (content && content->type == JSON_OBJECT) {
        json_t *multimodal = json_obj_get(content, "_multimodal");
        if (multimodal && multimodal->type == JSON_BOOL && multimodal->bool_val) {
            json_t *inner = json_obj_get(content, "content");
            if (inner && inner->type == JSON_ARRAY) {
                for (size_t i = 0; i < inner->c.count; i++) {
                    json_t *part = inner->c.items[i];
                    if (!part || part->type != JSON_OBJECT) continue;
                    const char *ptype = json_get_str(part, "type", "");
                    if (strcmp(ptype, "image") == 0 || strcmp(ptype, "image_url") == 0) {
                        count++;
                    }
                }
            }
        }
    }

    return count * cost_per_image;
}

/* ---- estimate_message_chars ---- */
/* Port of Python model_metadata._estimate_message_chars().
 * Counts serialized chars of a message dict. */
/* PoP: estimate_message_chars @ agent/model_metadata.py:_estimate_message_chars */
int estimate_message_chars(const json_t *msg) {
    if (!msg) return 0;
    char *serialized = json_serialize(msg);
    if (!serialized) return 0;
    int len = (int)strlen(serialized);
    free(serialized);
    return len;
}

/* PoP: estimate_tokens_rough @ agent/model_metadata.py:estimate_tokens_rough
 * Rough token estimate over TEXT: CJK/Hangul/Kana code points cost 1 each; everything else
 * ceil(UTF-8 bytes / 4). Byte-counting is not a style choice -- Cyrillic/Greek/Arabic are 2 bytes per
 * character, and counting characters would under-estimate them ~2x, letting a session ride the provider
 * ceiling below the compaction threshold. This is the building block the message-level estimate needs;
 * the message-level function above still sums content fields and is documented as a known gap. */
int estimate_tokens_rough_text(const char *text) {
    if (!text || !*text) return 0;
    size_t len = strlen(text);
    int all_ascii = 1;
    for (size_t i = 0; i < len; i++) {
        if ((unsigned char)text[i] >= 0x80) { all_ascii = 0; break; }
    }
    if (all_ascii) return (int)((len + 3) / 4);

    long dense = 0;
    size_t rest_bytes = 0;
    for (size_t i = 0; i < len; ) {
        unsigned char c = (unsigned char)text[i];
        unsigned int cp = c;
        size_t n = 1;
        if (c >= 0xF0) { n = 4; cp = (unsigned int)(c & 0x07); }
        else if (c >= 0xE0) { n = 3; cp = (unsigned int)(c & 0x0F); }
        else if (c >= 0xC0) { n = 2; cp = (unsigned int)(c & 0x1F); }
        if (i + n > len) { rest_bytes += len - i; break; }
        for (size_t k = 1; k < n; k++) cp = (cp << 6) | ((unsigned char)text[i + k] & 0x3F);
        /* Python _CJK_DENSE_RE: [\u1100-\u11ff\u2e80-\u9fff\ua960-\ua97f\uac00-\ud7af
         *                          \uf900-\ufaff\uff00-\uffef] */
        int is_dense = (cp >= 0x1100 && cp <= 0x11FF) || (cp >= 0x2E80 && cp <= 0x9FFF) ||
                       (cp >= 0xA960 && cp <= 0xA97F) || (cp >= 0xAC00 && cp <= 0xD7AF) ||
                       (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFF00 && cp <= 0xFFEF);
        if (is_dense) dense++; else rest_bytes += n;
        i += n;
    }
    return (int)(dense + (long)((rest_bytes + 3) / 4));
}

/* ---- estimate_messages_tokens_rough ---- */
/* Port of Python model_metadata.estimate_messages_tokens_rough().
 * Sums char-based tokens + image tokens for a message array.
 * Uses ceiling division: (total_chars + 3) / 4. */
/* PoP: estimate_messages_tokens_rough @ agent/model_metadata.py:estimate_messages_tokens_rough */
/* Python PERSISTENCE_ONLY_MESSAGE_FIELDS (16 keys), copied from live Python at edit time. */
static const char *const PM_PERSISTENCE_ONLY[] = {
    "_absorbed_message_uids", "_canonical_row", "_db_row_snapshot", "_merged_durable_rows",
    "_merged_turn_prefix", "_restored_from_store", "_retired_durable_rows", "_row_id",
    "_submit_row_session_id", "_tool_call_uid", "_tool_call_uids", "_unnamed_durable_rows",
    "display_kind", "display_metadata", "message_uid", "timestamp", NULL
};
static int pm_is_persistence_only(const char *k) {
    for (int i = 0; PM_PERSISTENCE_ONLY[i]; i++) if (strcmp(k, PM_PERSISTENCE_ONLY[i]) == 0) return 1;
    return 0;
}
static int pm_is_image_type(const char *t) {
    return t && (strcmp(t, "image") == 0 || strcmp(t, "image_url") == 0 || strcmp(t, "input_image") == 0);
}
/* Copy an array of reasoning items, BLANKING each item's encrypted_content.
 *
 * Python's shadow keeps `codex_reasoning_items` (it is NOT in unpriced_replay_fields) but the ciphertext never
 * gets priced by length: the shadow carries `"encrypted_content": ""` and the provider-reported size arrives
 * separately through codex_reasoning_replay_tokens(). The C priced the blob as text, so one 400-char reasoning
 * item added ~100 tokens that the reference charges as 29 (measured: C=129 vs PY=58). */
static json_t *pm_blank_item_ciphertext(const json_t *arr) {
    json_t *out = json_array();
    if (!out) return NULL;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *item = arr->c.items[i];
        if (!item || item->type != JSON_OBJECT) { json_append(out, json_copy(item)); continue; }
        json_t *copy = json_object();
        if (!copy) continue;
        for (size_t j = 0; j < item->c.count; j++) {
            const char *k = item->c.keys ? item->c.keys[j] : NULL;
            if (!k) continue;
            if (strcmp(k, "encrypted_content") == 0) { json_set(copy, k, json_string("")); continue; }
            json_set(copy, k, json_copy(item->c.items[j]));
        }
        json_append(out, copy);
    }
    return out;
}

/* PoP: codex_reasoning_replay_tokens @ agent/replayed_reasoning.py:codex_reasoning_replay_tokens
 *
 * Billed input cost of the encrypted reasoning a row replays. Compaction checkpoints are excluded outright.
 * Charged at the provider-reported stamp when one exists, else at the legacy char-based rate
 * (_DEFAULT_LEGACY_CHARS_PER_TOKEN 13.5, per-issuer overrides such as xai_responses 1.6), truncated like
 * Python's int(). */
#define PM_REPLAY_DEFAULT_CPT 13.5
#define PM_REPLAY_XAI_CPT      1.6

static int pm_legacy_replay_tokens(const json_t *items) {
    int sum = 0;
    for (size_t i = 0; i < items->c.count; i++) {
        json_t *it = items->c.items[i];
        if (!it || it->type != JSON_OBJECT) continue;
        const char *ec = json_get_str(it, "encrypted_content", NULL);
        if (!ec || !*ec) continue;
        const char *issuer = json_get_str(it, "_issuer_kind", NULL);
        double cpt = (issuer && strcmp(issuer, "xai_responses") == 0) ? PM_REPLAY_XAI_CPT : PM_REPLAY_DEFAULT_CPT;
        sum += (int)((double)strlen(ec) / cpt);
    }
    return sum;
}

/* stamped_reasoning_tokens(): top-level REQUEST key first, then display_metadata's stored stamp. */
static int pm_stamped_replay_tokens(const json_t *msg) {
    json_t *v = json_obj_get(msg, "_replayed_reasoning_tokens");
    if (v && v->type == JSON_NUMBER && v->num_val > 0) return (int)v->num_val;
    json_t *meta = json_obj_get(msg, "display_metadata");
    if (meta && meta->type == JSON_OBJECT) {
        json_t *m = json_obj_get(meta, "reasoning_tokens");
        if (m && m->type == JSON_NUMBER && m->num_val > 0) return (int)m->num_val;
    }
    return 0;
}

/* Public wrapper over the static helper so the Anthropic accounting chain (signed_thinking_replay_tokens)
 * shares ONE definition of "provider-reported reasoning size" instead of growing a second copy. */
int stamped_reasoning_tokens(const json_t *msg) { return pm_stamped_replay_tokens(msg); }

static int pm_replay_tokens(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    const char *type = json_get_str(msg, "type", NULL);
    if (type && strcmp(type, "reasoning") == 0) {
        json_t *one = json_array();
        if (!one) return 0;
        json_append(one, json_copy(msg));
        int n = pm_legacy_replay_tokens(one);
        json_free(one);
        return n;
    }
    const char *role = json_get_str(msg, "role", NULL);
    if (!role || strcmp(role, "assistant") != 0) return 0;
    json_t *items = json_obj_get(msg, "codex_reasoning_items");
    if (!items || items->type != JSON_ARRAY) return 0;
    json_t *reasoning = json_array();          /* items minus compaction checkpoints */
    if (!reasoning) return 0;
    for (size_t i = 0; i < items->c.count; i++) {
        json_t *it = items->c.items[i];
        if (!it || it->type != JSON_OBJECT) continue;
        const char *it_type = json_get_str(it, "type", NULL);
        if (it_type && strcmp(it_type, "compaction") == 0) continue;
        json_append(reasoning, json_copy(it));
    }
    int legacy = pm_legacy_replay_tokens(reasoning);
    json_free(reasoning);
    if (legacy <= 0) return 0;
    int stamped = pm_stamped_replay_tokens(msg);
    return stamped > 0 ? stamped : legacy;
}

static json_t *pm_strip_images_in_parts(const json_t *arr) {
    json_t *out = json_array();
    if (!out) return NULL;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *part = arr->c.items[i];
        if (part && part->type == JSON_OBJECT) {
            const char *t = json_get_str(part, "type", NULL);
            if (pm_is_image_type(t)) {
                json_t *ph = json_object();
                if (!ph) continue;
                json_set(ph, "type", json_string(t));
                json_set(ph, "image", json_string("[stripped]"));
                json_append(out, ph);
                continue;
            }
        }
        json_append(out, json_copy(part));
    }
    return out;
}
static json_t *pm_wire_shadow(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return NULL;
    const char *role = json_get_str(msg, "role", "");
    const char *sidecar = json_get_str(msg, "api_content", NULL);
    int sidecar_wins = sidecar && *sidecar && (strcmp(role, "user") == 0 || strcmp(role, "assistant") == 0);
    const char *rc = json_get_str(msg, "reasoning_content", NULL);
    int drop_reasoning = rc && *rc;
    json_t *shadow = json_object();
    if (!shadow) return NULL;
    for (size_t i = 0; i < msg->c.count; i++) {
        const char *k = msg->c.keys ? msg->c.keys[i] : NULL;
        json_t *v = msg->c.items[i];
        if (!k) continue;
        if (pm_is_persistence_only(k)) continue;
        /* _anthropic_content_blocks is an UNPRICED core field (agent.message_metadata._UNPRICED_CORE_FIELDS):
         * the reference drops it from the shadow and charges its images separately, so keeping it here added
         * its text to the estimate as well (22 vs 10 on a one-block message). */
        if (strcmp(k, "_anthropic_content_blocks") == 0) continue;
        if (drop_reasoning && strcmp(k, "reasoning") == 0) continue;
        if (strcmp(k, "api_content") == 0) {
            if (sidecar_wins) json_set(shadow, "content", json_copy(v));
            continue;
        }
        if (strcmp(k, "content") == 0) {
            if (sidecar_wins) continue;
            if (v && v->type == JSON_ARRAY) { json_set(shadow, k, pm_strip_images_in_parts(v)); continue; }
            if (v && v->type == JSON_OBJECT) {
                json_t *mm = json_obj_get(v, "_multimodal");
                if (mm && mm->type == JSON_BOOL && mm->bool_val) {
                    json_set(shadow, k, json_string(json_get_str(v, "text_summary", "")));
                    continue;
                }
            }
        }
        if (strcmp(k, "output") == 0 && v && v->type == JSON_ARRAY) {
            json_set(shadow, k, pm_strip_images_in_parts(v));
            continue;
        }
        if (strcmp(k, "encrypted_content") == 0) { json_set(shadow, k, json_string("")); continue; }
        if (strcmp(k, "codex_reasoning_items") == 0 && v && v->type == JSON_ARRAY) {
            json_set(shadow, k, pm_blank_item_ciphertext(v));
            continue;
        }
        json_set(shadow, k, json_copy(v));
    }
    return shadow;
}
/* Count image parts in an array. `any_image_type` = the full _IMAGE_PART_TYPES set
 * (image / image_url / input_image); otherwise only the literal "image" (the _anthropic_content_blocks set). */
static int pm_count_image_parts(const json_t *arr, int any_image_type) {
    if (!arr || arr->type != JSON_ARRAY) return 0;
    int n = 0;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *part = arr->c.items[i];
        if (!part || part->type != JSON_OBJECT) continue;
        const char *t = json_get_str(part, "type", NULL);
        if (!t) continue;
        if (any_image_type ? pm_is_image_type(t) : (strcmp(t, "image") == 0)) n++;
    }
    return n;
}

/* _count_image_tokens counts FOUR carrier shapes; the previous body read only the first, so an image arriving
 * by any other route cost 0 instead of the per-image price (1500 by default) -- measured 22 vs 1510, 9 vs 1509,
 * 24 vs 1524, and 1544 vs 4532 when all three extra carriers appeared in one message. Under-counting here is
 * the direction that lets a session ride the provider ceiling with the preflight staying quiet.
 *   1. content as an ARRAY of parts
 *   2. _anthropic_content_blocks (type "image" only)
 *   3. content as a {_multimodal: true, content: [...]} dict (image / image_url)
 *   4. output parts (converted Responses function_call_output) */
static int pm_count_images(const json_t *msg) {
    if (!msg || msg->type != JSON_OBJECT) return 0;
    int n = 0;
    json_t *c = json_obj_get(msg, "content");
    if (c && c->type == JSON_ARRAY) n += pm_count_image_parts(c, 1);
    n += pm_count_image_parts(json_obj_get(msg, "_anthropic_content_blocks"), 0);
    if (c && c->type == JSON_OBJECT) {
        json_t *mm = json_obj_get(c, "_multimodal");
        if (mm && mm->type == JSON_BOOL && mm->bool_val)
            n += pm_count_image_parts(json_obj_get(c, "content"), 1);
    }
    n += pm_count_image_parts(json_obj_get(msg, "output"), 1);
    return n;
}

/* PoP: estimate_message_tokens_without_images @ agent/model_metadata.py:_estimate_message_tokens_without_images
 *
 * Python: estimate_tokens_rough(str(_wire_message_shadow(msg) if isinstance(msg, dict) else msg)).
 * Public because the u_ wrapper in model_metadata.c calls it: that wrapper used to be a TAB-ECHO STUB that
 * parsed a "msg_json\tstate\ttokens" argument and printed the tokens field -- it read its own answer out of
 * the input, so the two gates bound to it could never fail. This is the real computation. */
int estimate_message_tokens_without_images(const json_t *msg) {
    if (!msg) return 0;
    json_t *shadow = pm_wire_shadow(msg);
    const json_t *target = shadow ? shadow : msg;
    char *repr = cpy_repr_json(target);
    int n = 0;
    if (repr) { n = estimate_tokens_rough_text(repr); free(repr); }
    if (shadow) json_free(shadow);
    return n;
}

/* _strip_stale_thinking_for_estimate: drop reasoning/reasoning_content from every assistant row EXCEPT the
 * newest one (and only where the row actually carries a truthy value).
 *
 * On non-echo routes stale reasoning rides the wire only for the newest assistant turn, so charging it on older
 * rows keeps the compaction TRIGGER in a different size class from the tail-budget walk that excludes it --
 * reasoning-heavy sessions then fire preflight forever. Python: _STALE_THINKING_ESTIMATE_KEYS =
 * ("reasoning", "reasoning_content").
 *
 * Returns a NEW array (shallow copies) or NULL when nothing needed stripping, so the caller can sum the
 * original in the common case. */
#define PM_STALE_THINKING_KEYS 2
static const char *PM_STALE_THINKING_KEY_NAMES[PM_STALE_THINKING_KEYS] = { "reasoning", "reasoning_content" };

static json_t *pm_strip_stale_thinking(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return NULL;
    size_t n = messages->c.count;
    size_t newest = (size_t)-1;
    for (size_t i = n; i-- > 0;) {
        json_t *m = messages->c.items[i];
        if (m && m->type == JSON_OBJECT && strcmp(json_get_str(m, "role", ""), "assistant") == 0) { newest = i; break; }
    }
    if (newest == (size_t)-1) return NULL;
    int any = 0;
    json_t *out = json_array();
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        json_t *m = messages->c.items[i];
        int strip = 0;
        if (i != newest && m && m->type == JSON_OBJECT &&
            strcmp(json_get_str(m, "role", ""), "assistant") == 0) {
            for (int k = 0; k < PM_STALE_THINKING_KEYS; k++) {
                json_t *v = json_obj_get(m, PM_STALE_THINKING_KEY_NAMES[k]);
                if (v && ((v->type == JSON_STRING && v->str_val && v->str_val[0]) ||
                          (v->type != JSON_STRING && v->type != JSON_NULL))) { strip = 1; break; }
            }
        }
        if (!strip) { json_append(out, json_copy(m)); continue; }
        any = 1;
        json_t *copy = json_object();
        if (!copy) continue;
        for (size_t j = 0; j < m->c.count; j++) {
            const char *key = m->c.keys ? m->c.keys[j] : NULL;
            if (!key) continue;
            int drop = 0;
            for (int k = 0; k < PM_STALE_THINKING_KEYS; k++)
                if (strcmp(key, PM_STALE_THINKING_KEY_NAMES[k]) == 0) { drop = 1; break; }
            if (drop) continue;
            json_set(copy, key, json_copy(m->c.items[j]));
        }
        json_append(out, copy);
    }
    if (!any) { json_free(out); return NULL; }
    return out;
}

int estimate_messages_tokens_rough(const json_t *messages);   /* defined below */

int estimate_messages_tokens_rough_ex(const json_t *messages, int charge_stale_thinking) {
    const json_t *use = messages;
    json_t *stripped = NULL;
    if (!charge_stale_thinking) {
        stripped = pm_strip_stale_thinking(messages);
        if (stripped) use = stripped;
    }
    int total = estimate_messages_tokens_rough(use);
    if (stripped) json_free(stripped);
    return total;
}

int estimate_messages_tokens_rough(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return 0;
    /* Python (agent/model_metadata.py): estimate_tokens_rough(str(_wire_message_shadow(msg))) per message,
     * plus images * current_image_token_cost(). This now does exactly that, over the three layers that were
     * built and verified separately: wire-shadow field rules, cpy_repr_json, estimate_tokens_rough_text.
     * IMPLEMENTED: wire-shadow field rules (including the ciphertext-blanking of codex_reasoning_items, which
     * is NOT an unpriced field -- the reference keeps the items and prices only their blanked form) and
     * codex_reasoning_replay_tokens(), incl. compaction exclusion and the provider stamp.
     * STILL MISSING, documented rather than assumed: the charge_stale_thinking=False variant (the C signature
     * takes no flag) and any provider-registered carrier keys beyond the core unpriced set. */
    int img_price = 1500;
    {
        json_t *_ic = w8_imagetoken_c457d3_current(NULL);
        if (_ic && _ic->type == JSON_NUMBER) img_price = (int)_ic->num_val;
        if (_ic) json_free(_ic);
    }
    int total = 0;
    for (size_t i = 0; i < messages->c.count; i++) {
        json_t *msg = messages->c.items[i];
        json_t *shadow = pm_wire_shadow(msg);
        const json_t *target = shadow ? shadow : msg;
        char *repr = cpy_repr_json(target);
        if (repr) { total += estimate_tokens_rough_text(repr); free(repr); }
        if (shadow) json_free(shadow);
        total += pm_count_images(msg) * img_price;
        total += pm_replay_tokens(msg);   /* Python: + codex_reasoning_replay_tokens(msg) per message */
    }
    return total;
}


/* ---- estimate_request_tokens_rough ---- */
/* Port of Python model_metadata.estimate_request_tokens_rough().
 * Estimates tokens for system_prompt + messages + tools. */
/* PoP: estimate_request_tokens_rough @ agent/model_metadata.py:estimate_request_tokens_rough */
/* _estimate_tools_tokens_rough: per tool, len(name) + len(description) + len(compact JSON of parameters),
 * summed then ceil/4. The previous body serialised the WHOLE tools array and divided its length by 4, which
 * counts every "type"/"function" key, brace and quote of the envelope: measured 47 vs 28 on one wrapped tool
 * and 194 vs 146 on three. Python also treats a missing/empty parameters object as {} (2 chars), never 0. */
/* Python's len() on a str counts CHARACTERS; strlen counts UTF-8 BYTES. Every schema
 * length in _estimate_tools_tokens_rough is len(some_str), so a Cyrillic or CJK
 * description was counted two or three times too large by the old body. */
static long pm_utf8_len(const char *s)
{
    long n = 0;
    for (const unsigned char *p = (const unsigned char *)s; p && *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

/* Port of _tool_name_for_cache(): function.name when function is a dict and its name is
 * a string, else tool.name when that is a string, else "". */
extern const char *mm_tool_name_for_cache(const json_t *tool);

static const char *pm_tool_name_for_cache(const json_t *tool)
{
    return mm_tool_name_for_cache(tool);
}

static int pm_estimate_tools_tokens(const json_t *tools) {
    if (!tools || tools->type != JSON_ARRAY) return 0;
    long chars = 0;
    for (size_t i = 0; i < tools->c.count; i++) {
        json_t *tool = tools->c.items[i];
        if (!tool || tool->type != JSON_OBJECT) continue;
        json_t *fn = json_obj_get(tool, "function");
        const json_t *src = (fn && fn->type == JSON_OBJECT) ? fn : tool;
        const char *name = json_get_str(src, "name", NULL);
        const char *desc = json_get_str(src, "description", NULL);
        if (name) chars += pm_utf8_len(name);
        if (desc) chars += pm_utf8_len(desc);
        json_t *params = json_obj_get(src, "parameters");
        if (params) {
            char *s = json_serialize(params);
            if (s) { chars += pm_utf8_len(s); free(s); }
            else chars += 2;
        } else {
            chars += 2;                      /* Python: `or {}` -> json.dumps({}) == "{}" */
        }
    }
    return (int)((chars + 3) / 4);
}

/* Public entry for the watercup gate: Python takes a list of tool dicts, the gate passes
 * the JSON text of that list. Same function, same question. */
int mm_estimate_tools_tokens_rough_json(const char *tools_json)
{
    if (!tools_json || !*tools_json) return 0;
    json_t *tools = json_parse(tools_json, NULL);
    if (!tools) return 0;
    int r = pm_estimate_tools_tokens(tools);
    json_free(tools);
    return r;
}

int estimate_request_tokens_rough(const json_t *messages,
                                   const char *system_prompt,
                                   const json_t *tools) {
    int total = 0;
    if (system_prompt && *system_prompt) {
        /* estimate_tokens_rough(), NOT (strlen+3)/4: the reference charges one token per CJK-dense codepoint
         * and ceil(UTF-8 bytes/4) for the rest. strlen is bytes, so the old term agreed for ASCII and for
         * Cyrillic/Greek and silently UNDER-counted CJK. estimate_tokens_rough_text is the port of exactly
         * that rule (already used by the message estimate), so reuse it instead of open-coding it again. */
        total += estimate_tokens_rough_text(system_prompt);
    }
    /* Python guards with `if messages:` / `if tools:` -- an EMPTY list is falsy. Testing the pointer instead
     * made an empty tools array serialise to "[]" and add 1 token to every request. */
    if (messages && messages->type == JSON_ARRAY && messages->c.count > 0) {
        total += estimate_messages_tokens_rough(messages);
    }
    if (tools && tools->type == JSON_ARRAY && tools->c.count > 0) {
        total += pm_estimate_tools_tokens(tools);
    }
    return total;
}

/* ---- Context probe tiers ---- */

/* Port of Python model_metadata.CONTEXT_PROBE_TIERS. */
const int CONTEXT_PROBE_TIERS[CONTEXT_PROBE_TIER_COUNT] = {
    256000,
    128000,
    64000,
    32000,
    16000,
    8000,
};

/* ---- get_next_probe_tier ---- */
/* Port of Python model_metadata.get_next_probe_tier().
 * Returns the next lower probe tier, or -1 if already at minimum. */
/* PoP: get_next_probe_tier @ agent/model_metadata.py:get_next_probe_tier */
int get_next_probe_tier(int current_length) {
    for (int i = 0; i < CONTEXT_PROBE_TIER_COUNT; i++) {
        if (CONTEXT_PROBE_TIERS[i] < current_length)
            return CONTEXT_PROBE_TIERS[i];
    }
    return -1;
}

/* ---- provider_context_cache_path ---- */
/* The reference has ONE context cache: _get_context_cache_path() -> context_length_cache.yaml.
 * This function used to resolve context_length_cache.json, so the loader read a file nothing ever
 * writes while save_context_length() filled the .yaml beside it: every lookup was a silent miss. */
/* PoP: provider_context_cache_path @ agent/model_metadata.py:_get_context_cache_path */
char *mm_get_context_cache_path(void);

void provider_context_cache_path(char *buf, size_t sz) {
    char *path = mm_get_context_cache_path();
    if (!buf || sz == 0) { free(path); return; }
    snprintf(buf, sz, "%s", path ? path : "");
    free(path);
}

/* ---- provider_context_cache_load ---- */
/* Port of Python model_metadata._load_context_cache_document(): YAML (utf-8-sig, BOM tolerated),
 * a non-dict or unreadable document is {}. The old body parsed the file as JSON at a .json path,
 * so it returned NULL for every real cache. */
json_t *mm_load_context_cache_document(void);

json_t *provider_context_cache_load(void) {
    return mm_load_context_cache_document();
}

/* ---- save_context_length (name parity) ---- */
/* Thin wrapper over mm_save_context_length (model_metadata.c), which is the faithful port:
 * non-positive guard, trailing-slash-canonical key, provenance revocation for the alias
 * triple, no-op skip, YAML write. The old body here had NONE of that -- it keyed on the raw
 * base_url, wrote JSON to a .yaml path, and ignored the source. */
extern void mm_save_context_length(const char *model, const char *base_url, long length,
                                   const char *source);

/* PoP: save_context_length @ agent/model_metadata.py:save_context_length */
int save_context_length(const char *model, const char *base_url, int length) {
    if (!model || !base_url) return 0;
    mm_save_context_length(model, base_url, (long)length, "");
    return 1;
}

/* ---- get_cached_context_length (name parity) ---- */
/* Port of Python model_metadata.get_cached_context_length().
 * Looks up model@base_url in the cache file. Returns -1 if not found. */
/* PoP: get_cached_context_length @ agent/model_metadata.py:get_cached_context_length */
int get_cached_context_length_ex(const char *model, const char *base_url, int bedrock_confirmed) {
    if (!model || !base_url) return -1;

    /* The document is {context_lengths: {model@url: N}} -- NOT a flat map. The old body read the
     * root and looked up "model@base_url" at TOP level, so it could never find anything
     * save_context_length() wrote: every cache hit in C silently became a miss. */
    json_t *doc = provider_context_cache_load();
    if (!doc) return -1;
    json_t *cache = json_obj_get(doc, "context_lengths");
    if (!cache || cache->type != JSON_OBJECT) { json_free(doc); return -1; }

    extern char *mm_context_cache_key(const char *model, const char *base_url);
    char *canon = mm_context_cache_key(model, base_url);
    char *literal = malloc(strlen(model) + strlen(base_url) + 3);
    char *slashed = NULL;
    if (literal) snprintf(literal, strlen(model) + strlen(base_url) + 3, "%s@%s", model, base_url);
    if (canon) {
        slashed = malloc(strlen(canon) + 2);
        if (slashed) snprintf(slashed, strlen(canon) + 2, "%s/", canon);
    }

    /* Legacy rows may carry a trailing slash, so probe the canonical key, the literal form and
     * the slashed canonical form -- in that order, first non-null wins. matched_key is the key the
     * answer CAME FROM: the bedrock provenance check is per-key, not per-model. */
    const char *cands[3] = {canon, literal, slashed};
    const char *matched_key = NULL;
    json_t *val = NULL;
    for (int i = 0; i < 3 && !val; i++) {
        if (!cands[i]) continue;
        json_t *v = json_obj_get(cache, cands[i]);
        if (v && v->type != JSON_NULL) { val = v; matched_key = cands[i]; }
    }

    int result = -1;
    if (val && val->type == JSON_NUMBER) {
        long length = (long)val->num_val;        /* type(length) is int */
        result = (int)length;
        if (bedrock_confirmed) {
            /* A generic write REVOKES the bedrock marker (save_context_length pops the alias
             * triple), so a confirmed read must find marker == this exact length or refuse: a
             * number that merely looks right is not evidence that Bedrock reported it. */
            json_t *confirmed = json_obj_get(doc, "bedrock_confirmed_v1");
            json_t *marker = (confirmed && confirmed->type == JSON_OBJECT && matched_key)
                                 ? json_obj_get(confirmed, matched_key) : NULL;
            if (!marker || marker->type != JSON_NUMBER || (long)marker->num_val != length)
                result = -1;
        }
    }

    free(canon); free(literal); free(slashed);
    json_free(doc);
    return result;
}

/* PoP: get_cached_context_length @ agent/model_metadata.py:get_cached_context_length */
int get_cached_context_length(const char *model, const char *base_url) {
    return get_cached_context_length_ex(model, base_url, 0);
}

/* ---- provider_context_cache_invalidate ---- */
/* Port of Python model_metadata._invalidate_cached_context_length().
 * Delegates to mm_invalidate_cached_context_length (model_metadata.c), which drops EVERY
 * key shape in BOTH sections. This body used to drop only the canonical key, wrote null
 * instead of removing the entry, and serialised JSON into the .yaml file. */
extern void mm_invalidate_cached_context_length(const char *model, const char *base_url);

int provider_context_cache_invalidate(const char *model, const char *base_url) {
    if (!model || !base_url) return 0;
    mm_invalidate_cached_context_length(model, base_url);
    return 1;
}

/* ---- detect_local_server_type ---- */
/* Port of Python model_metadata.detect_local_server_type().
 * Probes known local inference endpoints via HTTP GET and
 * returns the detected server type, or NULL if undetermined. */
/* PoP: detect_local_server_type @ agent/model_metadata.py:detect_local_server_type */
char *detect_local_server_type(const char *base_url, const char *api_key) {
    if (!base_url || !*base_url) return NULL;

    /* Normalize URL */
    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) return NULL;

    /* Strip /v1 suffix for probing */
    char server_url[512];
    size_t nlen = strlen(normalized);
    if (nlen >= 3 && strcmp(normalized + nlen - 3, "/v1") == 0) {
        memcpy(server_url, normalized, nlen - 3);
        server_url[nlen - 3] = '\0';
    } else {
        snprintf(server_url, sizeof(server_url), "%s", normalized);
    }
    free(normalized);

    /* Build Authorization header string */
    char *headers_str = NULL;
    if (api_key && *api_key) {
        json_t *hdr = provider_auth_headers(api_key);
        if (hdr) {
            const char *auth_val = json_get_str(hdr, "Authorization", NULL);
            if (auth_val) {
                size_t hlen = strlen(auth_val) + 32;
                headers_str = malloc(hlen);
                if (headers_str)
                    snprintf(headers_str, hlen, "Authorization: %s", auth_val);
            }
            json_free(hdr);
        }
    }

    /* Create HTTP client with 2s timeout */
    http_t *h = http_new(2);
    const char *result = NULL;
    char probe_url[1024];
    http_resp_t *r = NULL;

    /* LM Studio: GET {server_url}/api/v1/models */
    snprintf(probe_url, sizeof(probe_url), "%s/api/v1/models", server_url);
    r = http_get(h, probe_url, headers_str);
    if (r && r->status == 200) {
        result = "lm-studio";
        http_resp_free(r);
        r = NULL;
        goto done;
    }
    http_resp_free(r);
    r = NULL;

    /* Ollama: GET {server_url}/api/tags → check for "models" in body */
    snprintf(probe_url, sizeof(probe_url), "%s/api/tags", server_url);
    r = http_get(h, probe_url, headers_str);
    if (r && r->status == 200 && r->body && strstr(r->body, "models")) {
        result = "ollama";
        http_resp_free(r);
        r = NULL;
        goto done;
    }
    http_resp_free(r);
    r = NULL;

    /* llama.cpp: GET {server_url}/v1/props (fallback /props) */
    snprintf(probe_url, sizeof(probe_url), "%s/v1/props", server_url);
    r = http_get(h, probe_url, headers_str);
    if (!r || r->status != 200) {
        http_resp_free(r);
        r = NULL;
        snprintf(probe_url, sizeof(probe_url), "%s/props", server_url);
        r = http_get(h, probe_url, headers_str);
    }
    if (r && r->status == 200 && r->body && strstr(r->body, "default_generation_settings")) {
        result = "llamacpp";
        http_resp_free(r);
        r = NULL;
        goto done;
    }
    http_resp_free(r);
    r = NULL;

    /* vLLM: GET {server_url}/version → check for "version" in JSON response */
    snprintf(probe_url, sizeof(probe_url), "%s/version", server_url);
    r = http_get(h, probe_url, headers_str);
    if (r && r->status == 200 && r->body) {
        json_t *vdata = json_parse(r->body, NULL);
        if (vdata && vdata->type == JSON_OBJECT) {
            json_t *ver = json_obj_get(vdata, "version");
            if (ver && ver->type == JSON_STRING) {
                result = "vllm";
            }
        }
        json_free(vdata);
    }
    http_resp_free(r);

done:
    http_free(h);
    free(headers_str);

    if (result) return strdup(result);
    return NULL;
}

/* ---- add_model_aliases ---- */
/* Port of Python model_metadata._add_model_aliases().
 * Sets cache[model_id] = entry (via json_copy for ownership safety).
 * If model_id contains "/", the bare model part (after first "/") is
 * also added as an alias — but only if no entry already exists under
 * that key (setdefault semantics). */
/* PoP: add_model_aliases @ agent/model_metadata.py:_add_model_aliases */
void add_model_aliases(json_t *cache, const char *model_id, json_t *entry) {
    if (!cache || !model_id || !*model_id || !entry) return;

    /* Add primary entry */
    json_set(cache, model_id, json_copy(entry));

    /* Python: if "/" in model_id: cache.setdefault(model_id.split("/", 1)[1], entry).
     * split("/", 1)[1] of "a/" is the EMPTY string, and setdefault creates that
     * key -- this used to require a non-empty tail, so "a/" produced no alias at
     * all. setdefault semantics: only when the key is absent. */
    const char *slash = strchr(model_id, '/');
    if (slash) {
        const char *bare_model = slash + 1;
        json_t *existing = json_obj_get(cache, bare_model);
        if (!existing) {
            json_set(cache, bare_model, json_copy(entry));
        }
    }
}

/* ---- get_context_length_from_provider_error ---- */
/* Port of Python model_metadata.get_context_length_from_provider_error().
 * Returns a provider-reported lower context limit only if it's less than
 * the current_context_length. Returns -1 if no limit found. */
/* PoP: get_context_length_from_provider_error @ agent/model_metadata.py:get_context_length_from_provider_error */
int get_context_length_from_provider_error(const char *error_msg, int current_context_length) {
    int parsed = parse_context_limit_from_error(error_msg);
    if (parsed < 0) return -1;
    if (parsed < current_context_length) return parsed;
    return -1;
}

/* ---- Internal: POST to Ollama /api/show and return parsed values ---- */
/* Returns bitmask: bit 0 = model_info had context_length (sets *model_info_ctx),
 *           bit 1 = parameters had num_ctx (sets *num_ctx_val),
 *           or 0 on failure. */
static int ollama_query_api_show_internal(const char *model, const char *base_url,
                                           const char *api_key,
                                           int *model_info_ctx, int *num_ctx_val) {
    if (!model || !*model || !base_url || !*base_url) return 0;

    /* Normalize URL, strip /v1 */
    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) return 0;

    char server_url[512];
    size_t nlen = strlen(normalized);
    if (nlen >= 3 && strcmp(normalized + nlen - 3, "/v1") == 0) {
        memcpy(server_url, normalized, nlen - 3);
        server_url[nlen - 3] = '\0';
    } else {
        snprintf(server_url, sizeof(server_url), "%s", normalized);
    }
    free(normalized);

    /* Build POST body: {"name": model} */
    json_t *body = json_object();
    json_set(body, "name", json_string(model));
    char *body_str = json_serialize(body);
    json_free(body);
    if (!body_str) return 0;

    /* Build auth header */
    char *auth_header = NULL;
    if (api_key && *api_key) {
        size_t hlen = strlen(api_key) + 32;
        auth_header = malloc(hlen);
        if (auth_header)
            snprintf(auth_header, hlen, "Authorization: Bearer %s", api_key);
    }

    /* POST to /api/show */
    char probe_url[1024];
    snprintf(probe_url, sizeof(probe_url), "%s/api/show", server_url);

    http_t *h = http_new(5);
    http_resp_t *resp = http_post_json_auth(h, probe_url, body_str, auth_header);
    free(body_str);
    free(auth_header);

    if (!resp || resp->status != 200 || !resp->body) {
        http_resp_free(resp);
        http_free(h);
        return 0;
    }

    int result = 0;
    if (model_info_ctx) *model_info_ctx = -1;
    if (num_ctx_val) *num_ctx_val = -1;

    json_t *data = json_parse(resp->body, NULL);
    if (data && data->type == JSON_OBJECT) {
        /* Check model_info.*.context_length (GGUF training max) */
        json_t *model_info = json_obj_get(data, "model_info");
        if (model_info && model_info->type == JSON_OBJECT) {
            for (size_t i = 0; i < model_info->c.count; i++) {
                if (model_info->c.keys[i] && strstr(model_info->c.keys[i], "context_length")) {
                    json_t *val = model_info->c.items[i];
                    if (val && val->type == JSON_NUMBER) {
                        int ctx = (int)val->num_val;
                        if (ctx >= 1024) {
                            if (model_info_ctx) *model_info_ctx = ctx;
                            result |= 1;
                            break;
                        }
                    }
                }
            }
        }

        /* Check num_ctx from Modelfile parameters */
        const char *params = json_get_str(data, "parameters", NULL);
        if (params && *params && strstr(params, "num_ctx")) {
            char *params_copy = strdup(params);
            if (params_copy) {
                char *line = strtok(params_copy, "\n");
                while (line) {
                    if (strstr(line, "num_ctx")) {
                        char *last = NULL;
                        char *tok = strtok(line, " \t");
                        while (tok) { last = tok; tok = strtok(NULL, " \t"); }
                        if (last) {
                            char *end = NULL;
                            long val = strtol(last, &end, 10);
                            if (*end == '\0' && val >= 1024) {
                                if (num_ctx_val) *num_ctx_val = (int)val;
                                result |= 2;
                                break;
                            }
                        }
                    }
                    line = strtok(NULL, "\n");
                }
                free(params_copy);
            }
        }
    }

    json_free(data);
    http_resp_free(resp);
    http_free(h);
    return result;
}

/* ---- query_ollama_api_show ---- */
/* Port of Python model_metadata._query_ollama_api_show().
 * Provider-agnostic: POSTs to /api/show, parses response.
 * Resolution: model_info.*.context_length > num_ctx. */
/* PoP: query_ollama_api_show @ agent/model_metadata.py:_query_ollama_api_show */
int query_ollama_api_show(const char *model, const char *base_url, const char *api_key) {
    int model_ctx = -1, num_ctx = -1;
    int flags = ollama_query_api_show_internal(model, base_url, api_key, &model_ctx, &num_ctx);
    if (flags & 1) return model_ctx;   /* Prefer model_info context_length */
    if (flags & 2) return num_ctx;     /* Fall back to num_ctx */
    return -1;
}

/* ---- query_ollama_num_ctx ---- */
/* Port of Python model_metadata.query_ollama_num_ctx().
 * Strips provider prefix, verifies server is Ollama, then queries.
 * Resolution: num_ctx > model_info context_length. */
/* PoP: query_ollama_num_ctx @ agent/model_metadata.py:query_ollama_num_ctx */
int query_ollama_num_ctx(const char *model, const char *base_url, const char *api_key) {
    if (!model || !*model || !base_url || !*base_url) return -1;

    /* First, verify this is an Ollama server */
    char *server_type = detect_local_server_type(base_url, api_key);
    if (!server_type || strcmp(server_type, "ollama") != 0) {
        free(server_type);
        return -1;
    }
    free(server_type);

    /* Strip provider prefix from model name */
    char *bare_model = provider_strip_prefix(model);
    if (!bare_model) return -1;

    int model_ctx = -1, num_ctx = -1;
    int flags = ollama_query_api_show_internal(bare_model, base_url, api_key, &model_ctx, &num_ctx);
    free(bare_model);

    if (flags & 2) return num_ctx;     /* Prefer num_ctx (user override) */
    if (flags & 1) return model_ctx;   /* Fall back to model_info */
    return -1;
}

/* ---- Internal: parse a context length from a single model JSON object ---- */
/* Checks max_model_len, context_length, max_tokens fields. Returns -1 if none. */
static int parse_model_ctx_from_json(json_t *model_obj) {
    if (!model_obj || model_obj->type != JSON_OBJECT) return -1;
    const char *keys[] = {"max_model_len", "context_length", "max_tokens"};
    for (int i = 0; i < 3; i++) {
        json_t *val = json_obj_get(model_obj, keys[i]);
        if (val && val->type == JSON_NUMBER) {
            int ctx = (int)val->num_val;
            if (ctx >= 1024) return ctx;
        }
    }
    return -1;
}

/* ---- Internal: probe generic /v1/models/{model} endpoint ---- */
static int probe_v1_models_model(http_t *h, const char *server_url,
                                  const char *auth_header, const char *model) {
    char url[1024];
    snprintf(url, sizeof(url), "%s/v1/models/%s", server_url, model);
    http_resp_t *resp = http_get(h, url, auth_header);
    if (!resp || resp->status != 200 || !resp->body) {
        http_resp_free(resp);
        return -1;
    }
    json_t *data = json_parse(resp->body, NULL);
    http_resp_free(resp);
    int ctx = -1;
    if (data && data->type == JSON_OBJECT)
        ctx = parse_model_ctx_from_json(data);
    json_free(data);
    return ctx;
}

/* ---- Internal: probe generic /v1/models endpoint and match by ID ---- */
static int probe_v1_models_list(http_t *h, const char *server_url,
                                 const char *auth_header, const char *model) {
    char url[1024];
    snprintf(url, sizeof(url), "%s/v1/models", server_url);
    http_resp_t *resp = http_get(h, url, auth_header);
    if (!resp || resp->status != 200 || !resp->body) {
        http_resp_free(resp);
        return -1;
    }
    json_t *data = json_parse(resp->body, NULL);
    http_resp_free(resp);
    if (!data || data->type != JSON_OBJECT) { json_free(data); return -1; }
    json_t *models_list = json_obj_get(data, "data");
    if (!models_list || models_list->type != JSON_ARRAY) { json_free(data); return -1; }
    int ctx = -1;
    for (size_t i = 0; i < models_list->c.count; i++) {
        json_t *m = models_list->c.items[i];
        if (!m || m->type != JSON_OBJECT) continue;
        const char *mid = json_get_str(m, "id", "");
        if (!*mid) continue;
        if (model_id_matches__alt(mid, model)) {
            ctx = parse_model_ctx_from_json(m);
            break;
        }
    }
    json_free(data);
    return ctx;
}

/* ---- query_local_context_length ---- */
/* Port of Python model_metadata._query_local_context_length().
 * Probes local inference server endpoints to find the model's context length. */
/* PoP: query_local_context_length @ agent/model_metadata.py:_query_local_context_length */
int query_local_context_length(const char *model, const char *base_url, const char *api_key) {
    if (!model || !*model || !base_url || !*base_url) return -1;

    /* Strip provider prefix */
    char *bare_model = provider_strip_prefix(model);
    if (!bare_model) return -1;

    /* Normalize URL, strip /v1 */
    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) { free(bare_model); return -1; }

    char server_url[512];
    size_t nlen = strlen(normalized);
    if (nlen >= 3 && strcmp(normalized + nlen - 3, "/v1") == 0) {
        memcpy(server_url, normalized, nlen - 3);
        server_url[nlen - 3] = '\0';
    } else {
        snprintf(server_url, sizeof(server_url), "%s", normalized);
    }
    free(normalized);

    /* Build auth header */
    char *auth_header = NULL;
    if (api_key && *api_key) {
        size_t hlen = strlen(api_key) + 32;
        auth_header = malloc(hlen);
        if (auth_header)
            snprintf(auth_header, hlen, "Authorization: Bearer %s", api_key);
    }

    /* Detect server type */
    char *server_type = detect_local_server_type(base_url, api_key);

    /* Create HTTP client 3s timeout */
    http_t *h = http_new(3);
    int result = -1;

    /* 1. Ollama: POST /api/show */
    if (server_type && strcmp(server_type, "ollama") == 0) {
        result = query_ollama_api_show(bare_model, base_url, api_key);
        if (result > 0) goto done;
    }

    /* 2. LM Studio: GET /api/v1/models */
    if (server_type && strcmp(server_type, "lm-studio") == 0) {
        char url[1024];
        snprintf(url, sizeof(url), "%s/api/v1/models", server_url);
        http_resp_t *resp = http_get(h, url, auth_header);
        if (resp && resp->status == 200 && resp->body) {
            json_t *data = json_parse(resp->body, NULL);
            if (data && data->type == JSON_OBJECT) {
                json_t *models = json_obj_get(data, "models");
                if (models && models->type == JSON_ARRAY) {
                    for (size_t i = 0; i < models->c.count; i++) {
                        json_t *m = models->c.items[i];
                        if (!m || m->type != JSON_OBJECT) continue;
                        const char *key = json_get_str(m, "key", "");
                        const char *mid = json_get_str(m, "id", "");
                        if (model_id_matches__alt(key, bare_model) || model_id_matches__alt(mid, bare_model)) {
                            json_t *instances = json_obj_get(m, "loaded_instances");
                            if (instances && instances->type == JSON_ARRAY) {
                                for (size_t j = 0; j < instances->c.count; j++) {
                                    json_t *inst = instances->c.items[j];
                                    if (!inst || inst->type != JSON_OBJECT) continue;
                                    json_t *cfg = json_obj_get(inst, "config");
                                    if (cfg && cfg->type == JSON_OBJECT) {
                                        json_t *ctx_val = json_obj_get(cfg, "context_length");
                                        if (ctx_val && ctx_val->type == JSON_NUMBER) {
                                            int ctx = (int)ctx_val->num_val;
                                            if (ctx >= 1024) {
                                                result = ctx;
                                                goto lm_studio_done;
                                            }
                                        }
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
            }
            lm_studio_done:
            json_free(data);
        }
        http_resp_free(resp);
        if (result > 0) goto done;
    }

    /* 3. Generic: GET /v1/models/{model} */
    result = probe_v1_models_model(h, server_url, auth_header, bare_model);
    if (result > 0) goto done;

    /* 4. Generic: GET /v1/models → find model by ID */
    result = probe_v1_models_list(h, server_url, auth_header, bare_model);

done:
    http_free(h);
    free(server_type);
    free(auth_header);
    free(bare_model);
    return result;
}

/* ================================================================
 *  Model metadata HTTP query functions — ported from model_metadata.py
 * ================================================================ */

/* ---- query_anthropic_context_length ---- */
/* Port of Python model_metadata._query_anthropic_context_length().
 * Queries Anthropic's /v1/models endpoint for model context length.
 * Returns context length or -1 on failure/unsupported. */
/* PoP: query_anthropic_context_length @ agent/model_metadata.py:_query_anthropic_context_length */
int query_anthropic_context_length(const char *model, const char *base_url, const char *api_key) {
    if (!model || !*model || !base_url || !*base_url) return -1;
    /* OAuth tokens (sk-ant-oat*) cannot access /v1/models */
    if (!api_key || !*api_key || strncmp(api_key, "sk-ant-oat", 10) == 0)
        return -1;

    /* Normalize base URL, strip /v1 */
    char *base = provider_normalize_base_url(base_url);
    if (!base) return -1;
    size_t blen = strlen(base);
    if (blen >= 3 && strcmp(base + blen - 3, "/v1") == 0)
        base[blen - 3] = '\0';

    /* Build URL: {base}/v1/models?limit=1000 */
    char url[1024];
    snprintf(url, sizeof(url), "%s/v1/models?limit=1000", base);
    free(base);

    /* Build headers: x-api-key + anthropic-version */
    char headers[2048];
    snprintf(headers, sizeof(headers),
        "x-api-key: %s\r\n"
        "anthropic-version: 2023-06-01\r\n", api_key);

    http_t *h = http_new(10);
    if (!h) return -1;
    int result = -1;

    http_resp_t *resp = http_get(h, url, headers);
    if (resp && resp->status == 200 && resp->body) {
        json_t *data = json_parse(resp->body, NULL);
        if (data && data->type == JSON_OBJECT) {
            json_t *models_arr = json_obj_get(data, "data");
            if (models_arr && models_arr->type == JSON_ARRAY) {
                for (size_t i = 0; i < models_arr->c.count; i++) {
                    json_t *m = models_arr->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    const char *mid = json_get_str(m, "id", "");
                    if (strcmp(mid, model) == 0) {
                        json_t *ctx_val = json_obj_get(m, "max_input_tokens");
                        if (ctx_val && ctx_val->type == JSON_NUMBER) {
                            int ctx = (int)ctx_val->num_val;
                            if (ctx > 0) result = ctx;
                        }
                        break;
                    }
                }
            }
            json_free(data);
        }
    }
    http_resp_free(resp);
    http_free(h);
    return result;
}

/* ---- resolve_endpoint_context_length ---- */
/* Port of Python model_metadata._resolve_endpoint_context_length().
 * Resolves context length from an endpoint's live /models metadata.
 * Tries exact match first, then single-entry fallback, then fuzzy match. */
/* PoP: resolve_endpoint_context_length @ agent/model_metadata.py:_resolve_endpoint_context_length */
int resolve_endpoint_context_length(const char *model, const char *base_url, const char *api_key) {
    if (!model || !*model || !base_url || !*base_url) return -1;

    json_t *metadata = provider_fetch_endpoint_model_metadata(base_url, api_key, false);
    if (!metadata || metadata->type != JSON_OBJECT) { json_free(metadata); return -1; }

    int result = -1;

    /* Exact model match */
    json_t *matched = json_obj_get(metadata, model);
    if (matched && matched->type == JSON_OBJECT) {
        json_t *ctx_val = json_obj_get(matched, "context_length");
        if (ctx_val && ctx_val->type == JSON_NUMBER) {
            int ctx = (int)ctx_val->num_val;
            if (ctx >= 1024) result = ctx;
        }
    }

    /* Single entry fallback */
    if (result < 0 && metadata->c.count == 1) {
        json_t *entry = metadata->c.items[0];
        if (entry && entry->type == JSON_OBJECT) {
            json_t *ctx_val = json_obj_get(entry, "context_length");
            if (ctx_val && ctx_val->type == JSON_NUMBER) {
                int ctx = (int)ctx_val->num_val;
                if (ctx >= 1024) result = ctx;
            }
        }
    }

    /* Fuzzy match */
    if (result < 0) {
        for (size_t i = 0; i < metadata->c.count; i++) {
            const char *kname = metadata->c.keys ? metadata->c.keys[i] : "";
            if (!*kname) continue;
            json_t *entry = metadata->c.items[i];
            if (!entry || entry->type != JSON_OBJECT) continue;
            if (strstr(kname, model) || strstr(model, kname)) {
                json_t *ctx_val = json_obj_get(entry, "context_length");
                if (ctx_val && ctx_val->type == JSON_NUMBER) {
                    int ctx = (int)ctx_val->num_val;
                    if (ctx >= 1024) { result = ctx; break; }
                }
            }
        }
    }

    json_free(metadata);
    return result;
}

/* ================================================================
 *  Codex OAuth context length resolution
 * ================================================================ */

/* Static fallback dict: longest keys first for substring match */
static const struct { const char *slug; int ctx; } g_codex_oauth_fallback[] = {
    {"gpt-5.3-codex-spark", 128000},
    {"gpt-5.1-codex-max",   272000},
    {"gpt-5.1-codex-mini",  272000},
    {"gpt-5.3-codex",       272000},
    {"gpt-5.2-codex",       272000},
    {"gpt-5.4-mini",        272000},
    {"gpt-5.5",             272000},
    {"gpt-5.4",             272000},
    {"gpt-5.2",             272000},
    {"gpt-5",               272000},
};
#define CODEX_FALLBACK_COUNT (sizeof(g_codex_oauth_fallback) / sizeof(g_codex_oauth_fallback[0]))

/* ---- fetch_codex_oauth_context_lengths ---- */
/* Port of Python model_metadata.fetch_codex_oauth_context_lengths().
 * Probes chatgpt.com/backend-api/codex/models for per-slug context windows.
 * Returns json_t* dict of slug -> context_window, or NULL on failure.
 * Caller must json_free(). */
/* PoP: fetch_codex_oauth_context_lengths @ agent/model_metadata.py:fetch_codex_oauth_context_lengths */
json_t *fetch_codex_oauth_context_lengths(const char *access_token) {
    if (!access_token || !*access_token) return NULL;

    const char *url = "https://chatgpt.com/backend-api/codex/models?client_version=1.0.0";

    /* Build auth header */
    char headers[1024];
    snprintf(headers, sizeof(headers), "Authorization: Bearer %s\r\n", access_token);

    http_t *h = http_new(10);
    if (!h) return NULL;

    json_t *result = NULL;
    http_resp_t *resp = http_get(h, url, headers);
    if (resp && resp->status == 200 && resp->body) {
        json_t *data = json_parse(resp->body, NULL);
        if (data && data->type == JSON_OBJECT) {
            json_t *models_arr = json_obj_get(data, "models");
            if (models_arr && models_arr->type == JSON_ARRAY) {
                result = json_object();
                for (size_t i = 0; i < models_arr->c.count; i++) {
                    json_t *item = models_arr->c.items[i];
                    if (!item || item->type != JSON_OBJECT) continue;
                    const char *slug = json_get_str(item, "slug", "");
                    json_t *ctx_val = json_obj_get(item, "context_window");
                    if (*slug && ctx_val && ctx_val->type == JSON_NUMBER) {
                        int ctx = (int)ctx_val->num_val;
                        if (ctx > 0) {
                            char buf[32];
                            snprintf(buf, sizeof(buf), "%d", ctx);
                            json_set(result, slug, json_string(buf));
                        }
                    }
                }
            }
            json_free(data);
        }
    }
    http_resp_free(resp);
    http_free(h);
    return result;
}

/* ---- resolve_codex_oauth_context_length ---- */
/* Port of Python model_metadata._resolve_codex_oauth_context_length().
 * Resolves a Codex OAuth model's real context window.
 * Prefers live probe, falls back to hardcoded defaults via substring match. */
/* PoP: resolve_codex_oauth_context_length @ agent/model_metadata.py:_resolve_codex_oauth_context_length */
int resolve_codex_oauth_context_length(const char *model, const char *access_token) {
    if (!model || !*model) return -1;

    char *model_bare = provider_strip_prefix(model);
    if (!model_bare || !*model_bare) { free(model_bare); return -1; }

    int result = -1;

    /* Live probe */
    if (access_token && *access_token) {
        json_t *live = fetch_codex_oauth_context_lengths(access_token);
        if (live) {
            /* Exact match */
            json_t *entry = json_obj_get(live, model_bare);
            if (entry && entry->type == JSON_STRING) {
                result = atoi(entry->str_val);
            }
            /* Case-insensitive fallback */
            if (result < 0) {
                size_t mlen = strlen(model_bare);
                char *model_lower = malloc(mlen + 1);
                if (model_lower) {
                    for (size_t i = 0; i < mlen; i++)
                        model_lower[i] = tolower((unsigned char)model_bare[i]);
                    model_lower[mlen] = '\0';
                    for (size_t i = 0; i < live->c.count; i++) {
                        const char *k = live->c.keys ? live->c.keys[i] : "";
                        if (!*k) continue;
                        size_t klen = strlen(k);
                        char *klower = malloc(klen + 1);
                        if (!klower) continue;
                        for (size_t j = 0; j < klen; j++)
                            klower[j] = tolower((unsigned char)k[j]);
                        klower[klen] = '\0';
                        if (strcmp(klower, model_lower) == 0) {
                            json_t *val = live->c.items[i];
                            if (val && val->type == JSON_STRING) {
                                result = atoi(val->str_val);
                            }
                            free(klower);
                            break;
                        }
                        free(klower);
                    }
                    free(model_lower);
                }
            }
            json_free(live);
        }
    }

    /* Fallback: longest-key-first substring match over hardcoded defaults */
    if (result < 0) {
        size_t mlen = strlen(model_bare);
        char *model_lower = malloc(mlen + 1);
        if (model_lower) {
            for (size_t i = 0; i < mlen; i++)
                model_lower[i] = tolower((unsigned char)model_bare[i]);
            model_lower[mlen] = '\0';
            for (size_t i = 0; i < CODEX_FALLBACK_COUNT; i++) {
                if (strstr(model_lower, g_codex_oauth_fallback[i].slug)) {
                    result = g_codex_oauth_fallback[i].ctx;
                    break;
                }
            }
            free(model_lower);
        }
    }

    free(model_bare);
    return result;
}

/* ---- provider_fetch_model_metadata ---- */
/* Port of Python model_metadata.fetch_model_metadata().
 * Fetches model metadata from OpenRouter API with 1-hour TTL.
 * Returns json_t* dict keyed by model ID, or NULL on failure.
 * Caller must json_free(). */
/* PoP: provider_fetch_model_metadata @ agent/model_metadata.py:fetch_model_metadata */
json_t *provider_fetch_model_metadata(bool force_refresh) {
    /* Static in-memory cache */
    static json_t *g_cache = NULL;
    static time_t g_cache_time = 0;
    static const int CACHE_TTL = 3600;

    time_t now = time(NULL);
    if (!force_refresh && g_cache && (now - g_cache_time) < CACHE_TTL)
        return g_cache;

    const char *url = "https://openrouter.ai/api/v1/models";

    http_t *h = http_new(10);
    if (!h) return NULL;

    json_t *cache = NULL;
    http_resp_t *resp = http_get(h, url, NULL);
    if (resp && resp->status == 200 && resp->body) {
        json_t *data = json_parse(resp->body, NULL);
        if (data && data->type == JSON_OBJECT) {
            json_t *models_arr = json_obj_get(data, "data");
            if (models_arr && models_arr->type == JSON_ARRAY) {
                cache = json_object();
                for (size_t i = 0; i < models_arr->c.count; i++) {
                    json_t *model_entry = models_arr->c.items[i];
                    if (!model_entry || model_entry->type != JSON_OBJECT) continue;
                    const char *model_id = json_get_str(model_entry, "id", "");
                    if (!*model_id) continue;

                    json_t *entry = json_object();

                    json_t *ctx = json_obj_get(model_entry, "context_length");
                    json_set(entry, "context_length", ctx ? json_copy(ctx) : json_number(128000));

                    json_t *top_provider = json_obj_get(model_entry, "top_provider");
                    if (top_provider && top_provider->type == JSON_OBJECT) {
                        json_t *mct = json_obj_get(top_provider, "max_completion_tokens");
                        json_set(entry, "max_completion_tokens", mct ? json_copy(mct) : json_number(4096));
                    } else {
                        json_set(entry, "max_completion_tokens", json_number(4096));
                    }

                    const char *name = json_get_str(model_entry, "name", "");
                    if (*name)
                        json_set(entry, "name", json_string(name));
                    else
                        json_set(entry, "name", json_string(model_id));

                    json_t *pricing = json_obj_get(model_entry, "pricing");
                    if (pricing && pricing->type == JSON_OBJECT)
                        json_set(entry, "pricing", json_copy(pricing));

                    add_model_aliases(cache, model_id, entry);

                    const char *canonical = json_get_str(model_entry, "canonical_slug", "");
                    if (*canonical && strcmp(canonical, model_id) != 0)
                        add_model_aliases(cache, canonical, json_copy(entry));
                }
            }
            json_free(data);
        }
    }
    http_resp_free(resp);
    http_free(h);

    if (cache) {
        if (g_cache) json_free(g_cache);
        g_cache = cache;
        g_cache_time = now;
    }

    return g_cache ? json_copy(g_cache) : NULL;
}

/* ---- provider_fetch_endpoint_model_metadata ---- */
/* Port of Python model_metadata.fetch_endpoint_model_metadata().
 * Fetches model metadata from an OpenAI-compatible /models endpoint.
 * Returns json_t* dict keyed by model ID, or NULL on failure.
 * Caller must json_free(). */
/* PoP: provider_fetch_endpoint_model_metadata @ agent/model_metadata.py:fetch_endpoint_model_metadata */
json_t *provider_fetch_endpoint_model_metadata(const char *base_url, const char *api_key, bool force_refresh) {
    if (!base_url || !*base_url) return NULL;

    char *normalized = provider_normalize_base_url(base_url);
    if (!normalized) return NULL;

    if (is_openrouter_base_url(normalized)) {
        free(normalized);
        return NULL;
    }

    /* Static per-URL cache */
    static char g_last_url[512] = "";
    static json_t *g_cache = NULL;
    static time_t g_cache_time = 0;
    static const int CACHE_TTL = 300;

    time_t now = time(NULL);
    if (!force_refresh && g_cache && strcmp(g_last_url, normalized) == 0 && (now - g_cache_time) < CACHE_TTL) {
        free(normalized);
        return json_copy(g_cache);
    }

    /* Build candidate URLs */
    char candidates[2][512];
    int n_candidates = 0;
    snprintf(candidates[n_candidates], sizeof(candidates[0]), "%s", normalized);
    n_candidates++;

    size_t nlen = strlen(normalized);
    if (nlen >= 3 && strcmp(normalized + nlen - 3, "/v1") == 0) {
        char alt[512];
        size_t alen = nlen - 3;
        while (alen > 0 && normalized[alen - 1] == '/') alen--;
        memcpy(alt, normalized, alen);
        alt[alen] = '\0';
        if (strcmp(alt, normalized) != 0 && alen > 0) {
            snprintf(candidates[n_candidates], sizeof(candidates[0]), "%s", alt);
            n_candidates++;
        }
    } else {
        snprintf(candidates[n_candidates], sizeof(candidates[0]), "%s/v1", normalized);
        n_candidates++;
    }

    char *headers_str = NULL;
    if (api_key && *api_key) {
        size_t hlen = strlen(api_key) + 32;
        headers_str = malloc(hlen);
        if (headers_str)
            snprintf(headers_str, hlen, "Authorization: Bearer %s\r\n", api_key);
    }

    json_t *result_cache = NULL;
    http_t *h = http_new(10);

    for (int ci = 0; ci < n_candidates && !result_cache; ci++) {
        char url[1024];
        snprintf(url, sizeof(url), "%s/models", candidates[ci]);

        http_resp_t *resp = http_get(h, url, headers_str);
        if (resp && resp->status == 200 && resp->body) {
            json_t *data = json_parse(resp->body, NULL);
            if (data && data->type == JSON_OBJECT) {
                json_t *models_arr = json_obj_get(data, "data");
                if (models_arr && models_arr->type == JSON_ARRAY) {
                    result_cache = json_object();
                    for (size_t i = 0; i < models_arr->c.count; i++) {
                        json_t *model_entry = models_arr->c.items[i];
                        if (!model_entry || model_entry->type != JSON_OBJECT) continue;
                        const char *model_id = json_get_str(model_entry, "id", "");
                        if (!*model_id) continue;

                        json_t *entry = json_object();
                        const char *ename = json_get_str(model_entry, "name", "");
                        json_set(entry, "name", json_string(*ename ? ename : model_id));

                        int ctx = extract_context_length(model_entry);
                        if (ctx >= 0)
                            json_set(entry, "context_length", json_number(ctx));

                        int mct = extract_max_completion_tokens(model_entry);
                        if (mct >= 0)
                            json_set(entry, "max_completion_tokens", json_number(mct));

                        json_t *pricing = provider_extract_pricing(model_entry);
                        if (pricing)
                            json_set(entry, "pricing", pricing);

                        add_model_aliases(result_cache, model_id, entry);
                    }
                }
            }
            json_free(data);
        }
        http_resp_free(resp);
    }

    http_free(h);
    free(headers_str);

    if (result_cache) {
        snprintf(g_last_url, sizeof(g_last_url), "%s", normalized);
        if (g_cache) json_free(g_cache);
        g_cache = result_cache;
        g_cache_time = now;
        free(normalized);
        return json_copy(g_cache);
    }

    /* Cache empty result */
    snprintf(g_last_url, sizeof(g_last_url), "%s", normalized);
    if (g_cache) json_free(g_cache);
    g_cache = json_object();
    g_cache_time = now;
    free(normalized);
    return NULL;
}

/* ---- resolve_nous_context_length ---- */
/* Port of Python model_metadata._resolve_nous_context_length().
 * Resolves Nous Portal model context length via live portal then OR fallback.
 * Returns context length or -1 on failure. */
/* PoP: resolve_nous_context_length @ agent/model_metadata.py:_resolve_nous_context_length */
int resolve_nous_context_length(const char *model, const char *base_url, const char *api_key) {
    if (!model || !*model) return -1;

    /* 1. Portal first — the Nous /models endpoint is authoritative */
    if (base_url && *base_url) {
        int portal_ctx = resolve_endpoint_context_length(model, base_url, api_key);
        if (portal_ctx >= 0) return portal_ctx;
    }

    /* 2. OpenRouter metadata fallback */
    json_t *metadata = provider_fetch_model_metadata(false);
    if (!metadata || metadata->type != JSON_OBJECT) { json_free(metadata); return -1; }

    int result = -1;

    /* Direct model match */
    json_t *entry = json_obj_get(metadata, model);
    if (entry && entry->type == JSON_OBJECT) {
        json_t *ctx_val = json_obj_get(entry, "context_length");
        if (ctx_val && ctx_val->type == JSON_NUMBER) {
            int ctx = (int)ctx_val->num_val;
            /* Guard against Kimi-family 32K underreport */
            if (!(ctx <= 32768 && provider_model_suggests_kimi(model)))
                result = ctx;
        }
    }

    /* Normalized version match + bare-name match */
    if (result < 0) {
        char *normalized_model = provider_normalize_model_version(model);
        if (normalized_model) {
            for (size_t i = 0; i < metadata->c.count && result < 0; i++) {
                const char *or_id = metadata->c.keys ? metadata->c.keys[i] : "";
                if (!*or_id) continue;
                const char *slash = strrchr(or_id, '/');
                const char *bare = slash ? slash + 1 : or_id;
                json_t *m_entry = metadata->c.items[i];
                if (!m_entry || m_entry->type != JSON_OBJECT) continue;

                /* Bare name match */
                json_t *ctx_val_bare = json_obj_get(m_entry, "context_length");
                if (ctx_val_bare && ctx_val_bare->type == JSON_NUMBER) {
                    int ctx = (int)ctx_val_bare->num_val;
                    if (!(ctx <= 32768 && provider_model_suggests_kimi(or_id)))
                        result = ctx;
                }

                if (result < 0) {
                    char *norm_bare = provider_normalize_model_version(bare);
                    if (norm_bare && strcasecmp(norm_bare, normalized_model) == 0) {
                        json_t *ctx_val = json_obj_get(m_entry, "context_length");
                        if (ctx_val && ctx_val->type == JSON_NUMBER) {
                            int c = (int)ctx_val->num_val;
                            if (!(c <= 32768 && provider_model_suggests_kimi(or_id)))
                                result = c;
                        }
                    }
                    free(norm_bare);
                }
            }
            free(normalized_model);
        }
    }

    /* Prefix + suffix boundary match */
    if (result < 0) {
        size_t mlen = strlen(model);
        char *model_lower = malloc(mlen + 1);
        if (model_lower) {
            for (size_t i = 0; i < mlen; i++)
                model_lower[i] = tolower((unsigned char)model[i]);
            model_lower[mlen] = '\0';
            char *nm_lower = provider_normalize_model_version(model_lower);
            if (nm_lower) {
                size_t nmlen = strlen(nm_lower);
                for (size_t i = 0; i < metadata->c.count && result < 0; i++) {
                    const char *or_id = metadata->c.keys ? metadata->c.keys[i] : "";
                    if (!*or_id) continue;
                    const char *slash = strrchr(or_id, '/');
                    const char *bare = slash ? slash + 1 : or_id;
                    json_t *m_entry = metadata->c.items[i];
                    if (!m_entry || m_entry->type != JSON_OBJECT) continue;

                    /* Try bare name prefix match */
                    size_t blen = strlen(bare);
                    if (blen >= mlen && strncasecmp(bare, model_lower, mlen) == 0) {
                        if (blen == mlen || bare[mlen] == '-' || bare[mlen] == ':' || bare[mlen] == '.') {
                            json_t *ctx_val = json_obj_get(m_entry, "context_length");
                            if (ctx_val && ctx_val->type == JSON_NUMBER) {
                                int c = (int)ctx_val->num_val;
                                if (!(c <= 32768 && provider_model_suggests_kimi(or_id)))
                                    result = c;
                            }
                        }
                    }

                    /* Try normalized prefix match */
                    if (result < 0) {
                        char *norm_bare = provider_normalize_model_version(bare);
                        if (norm_bare) {
                            size_t nblen = strlen(norm_bare);
                            if (nblen >= nmlen && strncasecmp(norm_bare, nm_lower, nmlen) == 0) {
                                if (nblen == nmlen || norm_bare[nmlen] == '-' || norm_bare[nmlen] == ':') {
                                    json_t *ctx_val = json_obj_get(m_entry, "context_length");
                                    if (ctx_val && ctx_val->type == JSON_NUMBER) {
                                        int c = (int)ctx_val->num_val;
                                        if (!(c <= 32768 && provider_model_suggests_kimi(or_id)))
                                            result = c;
                                    }
                                }
                            }
                            free(norm_bare);
                        }
                    }
                }
                free(nm_lower);
            }
            free(model_lower);
        }
    }

    json_free(metadata);
    return result;
}

/* ---- get_model_context_length ---- */
/* Port of Python model_metadata.get_model_context_length().
 * Main orchestrator for model context length resolution.
 * Returns context length or DEFAULT_FALLBACK_CONTEXT (256K). */
/* PoP: get_model_context_length @ agent/model_metadata.py:get_model_context_length */
int get_model_context_length(const char *model, const char *base_url,
                                       const char *api_key, int config_context_length,
                                       const char *provider_name) {
    (void)api_key;
    /* 0. Explicit config override */
    if (config_context_length > 0)
        return config_context_length;

    if (!model || !*model) return DEFAULT_FALLBACK_CONTEXT;

    /* Strip provider prefix for cache lookups */
    char *bare_model = provider_strip_prefix(model);
    if (!bare_model || !*bare_model) { free(bare_model); return DEFAULT_FALLBACK_CONTEXT; }

    int result = -1;

    /* 1. Persistent cache (model+base_url) — skip for lmstudio */
    if (base_url && *base_url && provider_name && strcasecmp(provider_name, "lmstudio") != 0) {
        int cached = get_cached_context_length(bare_model, base_url);
        if (cached >= 0) {
            /* Invalidate stale Codex entries ≥400K */
            if (provider_name && strcasecmp(provider_name, "openai-codex") == 0 && cached >= 400000) {
                provider_context_cache_invalidate(bare_model, base_url);
            }
            /* Invalidate stale Kimi 32K entries */
            else if (cached <= 32768 && provider_model_suggests_kimi(bare_model)) {
                provider_context_cache_invalidate(bare_model, base_url);
            }
            /* Invalidate stale MiniMax-M3 ≤204800 entries */
            else if (cached <= 204800 && provider_model_suggests_minimax_m3(bare_model)) {
                provider_context_cache_invalidate(bare_model, base_url);
            }
            /* Nous Portal: bypass cache */
            else if (base_url && *base_url && provider_infer_from_url(base_url)) {
                /* Fall through to step 5b */
            }
            else {
                result = cached;
            }
        }
    }

    /* 2. Custom endpoint probe — skip for known providers */
    if (result < 0 && base_url && *base_url &&
        is_custom_endpoint(base_url) &&
        !provider_is_known_base_url(base_url)) {
        int ctx = resolve_endpoint_context_length(bare_model, base_url, api_key);
        if (ctx >= 1024) result = ctx;
    }

    /* 3. Anthropic /v1/models API */
    if (result < 0 && provider_name &&
        (strcasecmp(provider_name, "anthropic") == 0)) {
        int ctx = query_anthropic_context_length(bare_model, base_url, api_key);
        if (ctx > 0) result = ctx;
    }

    /* 4a. Codex OAuth */
    if (result < 0 && provider_name &&
        strcasecmp(provider_name, "openai-codex") == 0) {
        int ctx = resolve_codex_oauth_context_length(bare_model, api_key);
        if (ctx > 0) result = ctx;
    }

    /* 4b. Nous Portal */
    if (result < 0 && provider_name &&
        strcasecmp(provider_name, "nous") == 0) {
        int ctx = resolve_nous_context_length(bare_model, base_url, api_key);
        if (ctx > 0) result = ctx;
    }

    /* 5. Ollama native /api/show probe */
    if (result < 0 && base_url && *base_url) {
        int ctx = query_ollama_api_show(bare_model, base_url, api_key);
        if (ctx >= 1024) {
            result = ctx;
        }
    }

    /* 6. Fallback to default probe tiers */
    if (result < 0) {
        result = DEFAULT_FALLBACK_CONTEXT;
    }

    /* Save to persistent cache */
    if (result > 0 && base_url && *base_url && provider_name &&
        strcasecmp(provider_name, "lmstudio") != 0) {
        save_context_length(bare_model, base_url, result);
    }

    free(bare_model);
    return result;
}

/* Port of Python: _model_name_suggests_grok_4_3 — check if model has "grok-4.3" */
/* PoP: model_name_suggests_grok_4_3 @ agent/model_metadata.py:_model_name_suggests_grok_4_3 */
bool model_name_suggests_grok_4_3(const char *model) {
    if (!model || !model[0]) return false;
    for (const char *p = model; *p; p++) {
        if (strncasecmp(p, "grok-4.3", 8) == 0)
            return true;
    }
    return false;
}

/* PoP: mm_get_next_probe_tier @ agent/model_metadata.py:get_next_probe_tier */
/* Returns next lower tier or -1 (None). */
long mm_get_next_probe_tier(long current_length) {
    static const long TIERS[] = {256000, 128000, 64000, 32000, 16000, 8000};
    for (size_t i = 0; i < 6; i++)
        if (TIERS[i] < current_length) return TIERS[i];
    return -1;
}
