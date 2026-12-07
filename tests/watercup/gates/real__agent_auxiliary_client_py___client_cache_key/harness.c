/* gate: _client_cache_key core -- pack joined key components */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_client_cache_key_core(const char *provider, int async_mode,
                                        const char *base_url, const json_t *api_key_node,
                                        int api_key_callable,
                                        const char *api_mode,
                                        const json_t *runtime_node,
                                        int is_vision, const char *task,
                                        int task_prefers_fast,
                                        const char *pool_hint, const char *model,
                                        const char *home_key,
                                        const char *borrowed_pack);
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
        WCUP_BEGIN("_client_cache_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_client_cache_key_core(jstrv(fx, "provider"), jboolv(fx, "async_mode"),
            jstrv(fx, "base_url"), json_obj_get(fx, "api_key"), jboolv(fx, "api_key_callable"),
            jstrv(fx, "api_mode"), json_obj_get(fx, "runtime"),
            jboolv(fx, "is_vision"), jstrv(fx, "task"), jboolv(fx, "prefers_fast"),
            jstrv(fx, "pool_hint"), jstrv(fx, "model"),
            jstrv(fx, "home_key"), jstrv(fx, "borrowed"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_client_cache_key");
    }
    return 0;
}
