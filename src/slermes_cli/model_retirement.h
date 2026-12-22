/* model_retirement.h — provider-scoped model retirements: picker filtering + doctor/startup guidance.
 *
 * PoP: model_retirement @ slermes_cli/model_retirement.py
 *
 * Static on purpose: the guidance has to work when the configured model can no longer answer. Nothing here edits config
 * or picks a replacement -- a replacement is only SUGGESTED, because availability depends on the plan and client.
 */
#ifndef MODEL_RETIREMENT_H
#define MODEL_RETIREMENT_H

#include "slermes_json.h"

typedef struct {
    const char *provider;
    const char *model;
    const char *retired_on;     /* "YYYY-MM-DD" */
    const char *replacement;    /* "" when the vendor's notice names none */
    const char *scope;
    const char *source_url;
} mret_t;

/* The two normalizers the reference imports (slermes_cli.providers / slermes_cli.model_normalize). */
typedef struct {
    const char *(*normalize_provider)(const char *provider);
    const char *(*normalize_model_for_provider)(const char *model, const char *canonical_provider);
} mret_io_t;

#define MRET_CODEX_SCOPE "Codex with ChatGPT sign-in; OpenAI API keys are not affected"
#define MRET_CODEX_URL   "https://learn.chatgpt.com/docs/models#gpt-55-retirement"

const mret_t *mret_table(size_t *n);
const mret_t *mret_model_retirement(const char *provider, const char *model, const mret_io_t *io);

/* Returns {"config_path","configured_model","retirement":{...}} or NULL. */
json_t *mret_find_retired_primary_model(const json_t *config, const mret_io_t *io);

/* "Your configured model p/m was retired on October 14, 2026 (scope), so every request fails with HTTP 400. ..." */
char *mret_format_retirement_notice(const char *provider, const char *configured_model, const mret_t *r);

#endif /* MODEL_RETIREMENT_H */
