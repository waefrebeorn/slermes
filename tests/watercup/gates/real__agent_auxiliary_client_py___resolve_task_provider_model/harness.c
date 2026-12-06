/* gate: _resolve_task_provider_model core */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void auxc_resolve_task_provider_model_core(
    const json_t *task_cfg,
    const char *provider_in, const char *model_in, const char *base_url_in,
    const char *api_key_in, const char *scoped_key_value,
    const char *moa_provider_seam, const char *moa_model_seam,
    const char *openai_base_env,
    int provider_builtin_present, int provider_named_present,
    int cfg_builtin_present, int cfg_named_present,
    char *out, size_t out_sz);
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
        WCUP_BEGIN("_resolve_task_provider_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tcfg = fx ? json_obj_get(fx, "task_cfg") : NULL;
        char pack[4096];
        auxc_resolve_task_provider_model_core(tcfg,
            jstrv(fx, "provider"), jstrv(fx, "model"), jstrv(fx, "base_url"), jstrv(fx, "api_key"),
            jstrv(fx, "scoped_key"),
            jstrv(fx, "moa_provider"), jstrv(fx, "moa_model"),
            jstrv(fx, "openai_base_env"),
            jboolv(fx, "prov_builtin"), jboolv(fx, "prov_named"),
            jboolv(fx, "cfg_builtin"), jboolv(fx, "cfg_named"),
            pack, sizeof(pack));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_task_provider_model");
    }
    return 0;
}
