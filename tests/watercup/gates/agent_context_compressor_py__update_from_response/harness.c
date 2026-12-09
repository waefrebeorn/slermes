/* gate: agent_context_compressor_py__update_from_response
 * Wired harness (was a traced copy calling the substring-parse
 * stub). Calls cc_update_from_response_state; renders the
 * projected state "prompt|completion|total|real|ineffective|
 * verify|awaiting|omits" (real=null when unset). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

extern void cc_update_from_response_state(json_t *state, const json_t *usage);

static double fx_num(const json_t *fx, const char *key, double def) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_NUMBER) ? v->num_val : def;
}

static int fx_bool(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}

static long num_or(const json_t *state, const char *key, int *present) {
    const json_t *v = json_obj_get(state, key);
    *present = (v && v->type == JSON_NUMBER);
    return *present ? (long)v->num_val : 0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_update_from_response_state");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    json_set(state, "threshold_tokens",
             json_number(fx_num(fx, "threshold_tokens", 0.0)));
    json_set(state, "_ineffective_compression_count",
             json_number(fx_num(fx, "ineffective", 0.0)));
    json_set(state, "_verify_compaction_cleared_threshold",
             json_bool(fx_bool(fx, "verify")));
    json_set(state, "awaiting_real_usage_after_compression",
             json_bool(fx_bool(fx, "awaiting")));
    json_set(state, "_provider_omits_usage",
             json_bool(fx_bool(fx, "omits")));
    const json_t *usage = fx ? json_obj_get(fx, "usage") : NULL;
    cc_update_from_response_state(state, usage);
    int pres = 0;
    long prompt = num_or(state, "last_prompt_tokens", &pres);
    long completion = num_or(state, "last_completion_tokens", &pres);
    long total = num_or(state, "last_total_tokens", &pres);
    long real = num_or(state, "last_real_prompt_tokens", &pres);
    char realbuf[32];
    if (pres) snprintf(realbuf, sizeof(realbuf), "%ld", real);
    else snprintf(realbuf, sizeof(realbuf), "null");
    long ineff = num_or(state, "_ineffective_compression_count", &pres);
    char pack[256];
    snprintf(pack, sizeof(pack), "%ld|%ld|%ld|%s|%ld|%s|%s|%s",
             prompt, completion, total, realbuf, ineff,
             fx_bool(state, "_verify_compaction_cleared_threshold") ? "true" : "false",
             fx_bool(state, "awaiting_real_usage_after_compression") ? "true" : "false",
             fx_bool(state, "_provider_omits_usage") ? "true" : "false");
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_update_from_response_state");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_update_from_response_state <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
