/* gate: agent_context_compressor_py___fallback_to_main_for_compression
 * Wired harness (was a traced copy calling a cli_ outparam twin).
 * Calls cc_flow_fallback_to_main_for_compression with NULL io
 * (logger/clear-cooldown seams inert); renders projected state:
 * fallen_back|failure_error|failure_model|summary_model|
 * telemetry.fallback_used|telemetry.failure_class */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

typedef struct {
    const char *type;
    const char *message;
    int status_code;
    int has_status;
    const char *code;
    int unscoped_secret;
} exc_shim_t;

extern void cc_flow_fallback_to_main_for_compression(void *io, json_t *state,
                                                     const exc_shim_t *e,
                                                     const char *reason,
                                                     const char *failed_model);

static const char *fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_fallback_to_main_for_compression");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const char *sm = fx_str(fx, "summary_model");
    json_set(state, "summary_model", json_string(sm ? sm : ""));
    const char *aux = fx_str(fx, "_last_aux_resolved_model");
    json_set(state, "_last_aux_resolved_model", json_string(aux ? aux : ""));
    json_set(state, "model", json_string("main-model"));
    json_t *tele = json_obj_get(fx, "telemetry");
    if (tele && tele->type == JSON_OBJECT) {
        json_t *tc = json_object();
        const json_t *fcv = json_obj_get(tele, "failure_class");
        if (fcv) json_set(tc, "failure_class", json_copy(fcv));
        json_set(state, "_active_compression_telemetry", tc);
    }
    exc_shim_t e;
    memset(&e, 0, sizeof(e));
    e.type = "RuntimeError";
    const char *msg = fx_str(fx, "error");
    e.message = msg ? msg : "";
    e.status_code = -1;
    const char *failed_model = fx_str(fx, "failed_model");
    cc_flow_fallback_to_main_for_compression(NULL, state, &e,
                                             fx_str(fx, "reason"),
                                             failed_model);
    const json_t *fb = json_obj_get(state, "_summary_model_fallen_back");
    const json_t *fe = json_obj_get(state, "_last_aux_model_failure_error");
    const json_t *fm = json_obj_get(state, "_last_aux_model_failure_model");
    const json_t *n_sm = json_obj_get(state, "summary_model");
    const json_t *tel = json_obj_get(state, "_active_compression_telemetry");
    const json_t *fu = tel ? json_obj_get(tel, "fallback_used") : NULL;
    const json_t *fcv2 = tel ? json_obj_get(tel, "failure_class") : NULL;
    char pack[1024];
    snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s|%s",
             (fb && fb->type == JSON_BOOL && fb->bool_val) ? "true" : "false",
             (fe && fe->type == JSON_STRING) ? fe->str_val : "",
             (fm && fm->type == JSON_STRING) ? fm->str_val : "null",
             (n_sm && n_sm->type == JSON_STRING) ? n_sm->str_val : "",
             (fu && fu->type == JSON_BOOL && fu->bool_val) ? "true" : "false",
             (fcv2 && fcv2->type == JSON_STRING) ? fcv2->str_val : "null");
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_fallback_to_main_for_compression");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
