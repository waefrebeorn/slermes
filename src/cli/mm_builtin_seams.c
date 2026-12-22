/*
 * mm_builtin_seams.c — REAL providers for flow seams whose collaborator now exists as a C port.
 *
 * The flow port (src/cli/model_metadata_flow.c) resolves every collaborator through an injected `io` script,
 * which is right for the oracle harness (it scripts results and diffs the trace against live Python) and useless
 * in the shipping binary: with no script, a seam returns None and the flow computes nothing. Rather than make the
 * flow file depend on the whole Anthropic conversion chain -- which would force the harness to link http/path and
 * every other leaf, and would change the behaviour of the 219 baked oracle cases -- the flow calls a REGISTERED
 * provider (mm_register_builtin_seam) and this file supplies it.
 *
 * Registration happens from a constructor, so linking this object is all a binary needs to do.
 */
#include <stdio.h>
#include <string.h>
#include "slermes_json.h"

/* defined in src/cli/model_metadata_flow.c */
void mm_register_builtin_seam(json_t *(*provider)(const char *name, json_t *args));

/* the real port, measured by tests/test_native_anthropic_projection_parity.py (8/8) */
int antr_native_anthropic_accounting_projection(const json_t *messages, json_t **out_projected,
                                                json_t **out_replayed);

static json_t *mm_seam_get(const json_t *args, const char *key) {
    if (!args || args->type != JSON_OBJECT) return NULL;
    return json_obj_get(args, key);
}

/* The ordinary estimators are seams here too, and they are what the flow ADDS the replayed cost to. Without
 * them the flow returns the replay term ALONE (measured: 300 for a stamped row, 0 for a user-only list) -- which
 * looks like a plausible number and is the wrong quantity. */
int estimate_messages_tokens_rough(const json_t *messages);
int estimate_request_tokens_rough(const json_t *messages, const char *system_prompt, const json_t *tools);

static json_t *mm_seam_estimate_messages(json_t *args);
static json_t *mm_seam_estimate_request(json_t *args);
static json_t *mm_builtin_provider(const char *name, json_t *args);

/* native_anthropic_accounting_projection(messages) -> (projected, replayed) */
static json_t *mm_builtin_provider(const char *name, json_t *args) {
    if (!name) return NULL;
    if (strcmp(name, "estimate_messages_tokens_rough") == 0) return mm_seam_estimate_messages(args);
    if (strcmp(name, "estimate_request_tokens_rough") == 0) return mm_seam_estimate_request(args);
    if (strcmp(name, "native_anthropic_accounting_projection") != 0) return NULL;
    json_t *proj = NULL, *rep = NULL;
    if (antr_native_anthropic_accounting_projection(mm_seam_get(args, "messages"), &proj, &rep) != 0)
        return NULL;
    json_t *tup = json_array();
    if (!tup) { if (proj) json_free(proj); if (rep) json_free(rep); return NULL; }
    json_append(tup, proj ? proj : json_null());
    json_append(tup, rep ? rep : json_array());
    return tup;
}

static json_t *mm_seam_estimate_messages(json_t *args) {
    return json_number(estimate_messages_tokens_rough(mm_seam_get(args, "messages")));
}

static json_t *mm_seam_estimate_request(json_t *args) {
    const json_t *sp = mm_seam_get(args, "system_prompt");
    const char *sys = (sp && sp->type == JSON_STRING && sp->str_val) ? sp->str_val : "";
    return json_number(estimate_request_tokens_rough(mm_seam_get(args, "messages"), sys,
                                                    mm_seam_get(args, "tools")));
}

#if defined(__GNUC__)
__attribute__((constructor))
#endif
static void mm_builtin_seams_register(void) {
    mm_register_builtin_seam(mm_builtin_provider);
}
