/* gate: _build_call_kwargs core -- fixture-driven seams; pack kwargs dump */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_build_call_kwargs_core(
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
    const char *session_id);
extern int auxc_fixed_temperature_for_model(const char *model);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
static int jboolv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_BOOL && v->bool_val) ? 1 : 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_call_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *model = jstrv(fx, "model");
        int ftc = auxc_fixed_temperature_for_model(model);
        double ftv = ftc == 5 ? 0.5 : 0.0;
        json_t *tv = fx ? json_obj_get(fx, "timeout") : NULL;
        double timeout = tv && tv->type == JSON_NUMBER ? tv->num_val : 30.0;
        char *rr = auxc_build_call_kwargs_core(model,
            json_obj_get(fx, "messages"), json_obj_get(fx, "temperature"),
            json_obj_get(fx, "max_tokens"), json_obj_get(fx, "tools"),
            timeout, json_obj_get(fx, "extra_body"), json_obj_get(fx, "reasoning_config"),
            jstrv(fx, "base_url"), jstrv(fx, "task"),
            json_obj_get(fx, "no_progress_timeout"),
            ftc, ftv,
            jboolv(fx, "forbids") ? 1 : 0,
            jboolv(fx, "forwards") ? 1 : 0,
            jstrv(fx, "max_key"),
            json_obj_get(fx, "custom_inherited"),
            jstrv(fx, "session_id"));
        char pack[65536];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_call_kwargs");
    }
    return 0;
}
