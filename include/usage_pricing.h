#ifndef USAGE_PRICING_H
#define USAGE_PRICING_H

/*
 * usage_pricing.h — Token cost estimation for Slermes C.
 *
 * Per-model and per-family pricing for cost estimation.
 * Python equivalent: agent/usage_pricing.py
 *
 * MIT License — WuBu Slermes Project
 */

#include <stdbool.h>
#include <stddef.h>

#include "slermes_json.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PRICING_MODEL_NAME_MAX 64
#define PRICING_PROVIDER_MAX   32
#define PRICING_SOURCE_MAX     32

/* Cost status labels matching Python's CostStatus */
typedef enum {
    COST_STATUS_ACTUAL   = 0,  /* fetched from provider API */
    COST_STATUS_ESTIMATED,      /* from docs snapshot / family rates */
    COST_STATUS_INCLUDED,       /* included in subscription */
    COST_STATUS_UNKNOWN,        /* no pricing data */
} cost_status_t;

/* Cost estimate result */
typedef struct {
    double     input_cost;       /* USD */
    double     output_cost;      /* USD */
    double     cache_read_cost;  /* USD */
    double     cache_write_cost; /* USD */
    double     total_cost;       /* USD */
    cost_status_t status;
    char       source[PRICING_SOURCE_MAX];  /* e.g. "family_rates", "docs_snapshot" */
    char       label[64];        /* e.g. "gpt-4o: $10/$30 per 1M tokens" */
    bool       has_pricing;      /* true if model is known */
} usage_cost_t;

/* Token usage breakdown */
typedef struct {
    long long input_tokens;
    long long output_tokens;
    long long cache_read_tokens;
    long long cache_write_tokens;
    long long reasoning_tokens;
    int       request_count;
} usage_counts_t;

/* === Core API === */

/* Estimate cost for given token usage and model.
 * Uses per-model rates when available, falls back to family-level rates.
 * Model name can include provider prefix (e.g. "anthropic/claude-sonnet-4-6"). */
usage_cost_t usage_pricing_estimate(const char *model, const usage_counts_t *usage);

/* Check if a model has known pricing.
 * Returns true if per-model or per-family rates exist. */
bool usage_pricing_known(const char *model);

/* Format a floating-point USD cost as compact human string.
 * e.g. $0.00, $0.12, $1.50, $12.34, $123.45
 * Returns a pointer to a static buffer (NOT thread-safe). */
const char *usage_pricing_format_cost(double usd);

/* Format a duration in seconds as compact human string.
 * e.g. "0s", "30s", "2m", "1h", "3d"
 * Returns a pointer to a static buffer (NOT thread-safe). */
const char *usage_pricing_format_duration(double seconds);

/* Extract prompt token count from usage counts (port of Python prompt_tokens). */
int prompt_tokens(const usage_counts_t *usage);

/* Calculate total token count across all categories (port of Python total_tokens). */
int total_tokens(const usage_counts_t *usage);

/* Normalize usage counts — returns a copy with all fields initialized (port of normalize). */
/* Port of Python: normalize */
usage_counts_t normalize(const usage_counts_t *usage);

/* === Billing route resolution (port of Python: resolve_billing_route) === */

typedef enum {
    BILLING_DOCS_SNAPSHOT,   /* official pricing table lookup */
    BILLING_MODELS_API,      /* API-fetched model metadata (OpenRouter/Nous) */
    BILLING_SUB_INCLUDED,    /* subscription-included (OpenAI Codex) */
    BILLING_UNKNOWN,
} billing_mode_t;

typedef struct {
    char  provider[PRICING_PROVIDER_MAX];
    char  model_name[PRICING_MODEL_NAME_MAX];
    char  base_url[256];
    billing_mode_t mode;
} billing_route_t;

/* Resolve the billing provider + mode from model name + optional provider/base_url.
 * Faithful port of agent/usage_pricing.py:resolve_billing_route. */
billing_route_t resolve_billing_route(const char *model_name,
                                                     const char *provider,
                                                     const char *base_url);

/* Normalize raw API response usage into canonical token buckets.
 * Faithful 3-way port of agent/usage_pricing.py:normalize_usage
 * (anthropic_messages / codex_responses / openai-chat-completions shapes).
 * response_usage is a JSON object with provider-specific fields. */
usage_counts_t normalize_usage(const char *provider,
                                              const char *api_mode,
                                              const json_t *response_usage);

/* Format an integer token count compactly (e.g. 1234 -> "1.23K", -5000 -> "-5K").
 * Faithful port of agent/usage_pricing.py:format_token_count_compact.
 * Returns a pointer to a static buffer (NOT thread-safe). */
const char *usage_pricing_format_token_count(long long value);

/* Normalize a Bedrock model id to its bare foundation-model form
 * (strip us./global./eu./ap./jp. region prefix, dots->dashes in versions).
 * Faithful port of agent/usage_pricing.py:_normalize_bedrock_model_name. */
void usage_pricing_normalize_bedrock_model(const char *model, char *out, size_t out_size);

/* Normalize an Anthropic model name variant to canonical form
 * (claude-opus-4.7, strip anthropic/ prefix, dots->dashes).
 * Faithful port of agent/usage_pricing.py:_normalize_anthropic_model_name. */
void usage_pricing_normalize_anthropic_model(const char *model, char *out, size_t out_size);

/* Format a cost amount as a display label (faithful port of
 * agent/usage_pricing.py:format_cost_label): "$0.00" for zero,
 * "~$%.4f" for sub-cent (< $0.01, with the "~$0.0000" -> "~$<0.0001"
 * honesty guard), "~$%.2f" otherwise. Writes into caller buffer. */
void usage_pricing_format_cost_label(double amount, char *buf, size_t bufsz);

#ifdef __cplusplus
}
#endif

#endif /* USAGE_PRICING_H */
