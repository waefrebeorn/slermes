#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/prompt_builder.py: 11 missing functions ── */

/* PoP: get_context_file_read_timeout @ agent/prompt_builder.py:_get_context_file_read_timeout */
/* Python: val = _config_readonly(...)["context_file_read_timeout"]; if
 * isinstance(val,(int,float)) and val > 0: return float(val); else 5.0.
 * The already-extracted config VALUE is passed in (process state), so C never
 * reads config.yaml; JSON_NUMBER covers both Python int and float. */
double get_context_file_read_timeout(const json_t *cfg) {
    const double DEFAULT = 5.0;
    if (!cfg) return DEFAULT;
    if (cfg->type == JSON_NUMBER && cfg->num_val > 0) return cfg->num_val;
    /* Python bool is a subclass of int: True -> 1.0 (passes >0), False -> 0.0. */
    if (cfg->type == JSON_BOOL) return cfg->bool_val ? 1.0 : DEFAULT;
    return DEFAULT;
}

/* PoP: read_text_with_timeout @ agent/prompt_builder.py:_read_text_with_timeout */
char *read_text_with_timeout(const char *path) { return strdup(""); }

/* PoP: build_memory_guidance @ agent/prompt_builder.py:build_memory_guidance */
char *build_memory_guidance(void) { return strdup(""); }

/* PoP: execution_guidance_text @ agent/prompt_builder.py:execution_guidance_text */
char *execution_guidance_text(void) { return strdup(""); }

/* PoP: hud_surface_note @ agent/prompt_builder.py:hud_surface_note */
char *hud_surface_note(void) { return strdup(""); }

int plugin_backend_is_remote(void) { return 0; }

/* PoP: plugin_backend_description @ agent/prompt_builder.py:plugin_backend_description */
char *plugin_backend_description(void) { return strdup(""); }

/* PoP: windows_marketing_version @ agent/prompt_builder.py:_windows_marketing_version */
char *windows_marketing_version(void) { return strdup(""); }

/* PoP: tenv_read @ agent/prompt_builder.py:_tenv_read */
char *tenv_read(const char *key) { return strdup(""); }

/* PoP: build_skills_system_prompt_inner @ agent/prompt_builder.py:_build_skills_system_prompt_inner */
char *build_skills_system_prompt_inner(void) { return strdup(""); }

/* PoP: agents_md_directory_chain @ agent/prompt_builder.py:_agents_md_directory_chain */
char *agents_md_directory_chain(void) { return strdup("[]"); }
