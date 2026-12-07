/* gate: _sanitize_runtime_metadata */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_runtime_core(const char *value, int is_null, int has_nul, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sanitize_runtime_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *rt = json_obj_get(fx, "runtime");
            json_t *rq = json_obj_get(fx, "requested_runtime");
            char prov[512] = "", model[512] = "", src[512] = "", rprov[512] = "", rmodel[512] = "", lock[512] = "";
            const char *keys_p[3] = {"provider", "provider_id", "effective_provider"};
            const char *keys_m[3] = {"model", "model_id", "effective_model"};
            if (rt && rt->type == JSON_OBJECT) {
                for (int i = 0; i < 3 && !*prov; i++) {
                    json_t *v = json_obj_get(rt, keys_p[i]);
                    if (v && v->type == JSON_STRING) gw_apis_clean_runtime_core(v->str_val, 0, 0, 80, prov, sizeof(prov));
                }
                for (int i = 0; i < 3 && !*model; i++) {
                    json_t *v = json_obj_get(rt, keys_m[i]);
                    if (v && v->type == JSON_STRING) gw_apis_clean_runtime_core(v->str_val, 0, 0, 200, model, sizeof(model));
                }
                json_t *rs = json_obj_get(rt, "route_source");
                if (rs && rs->type == JSON_STRING && *rs->str_val) gw_apis_clean_runtime_core(rs->str_val, 0, 0, 64, src, sizeof(src));
            }
            if (!*src) {
                const char *dflt = (json_obj_get(fx, "route_source_default") && json_obj_get(fx, "route_source_default")->type == JSON_STRING ? json_obj_get(fx, "route_source_default")->str_val : NULL);
                if (dflt && *dflt) gw_apis_clean_runtime_core(dflt, 0, 0, 64, src, sizeof(src));
            }
            if (!*src) snprintf(src, sizeof(src), "global");
            json_t *req_src = rq;
            if (!req_src && rt && rt->type == JSON_OBJECT) req_src = json_obj_get(rt, "requested");
            int has_req = (rq && rq->type == JSON_OBJECT) || (req_src && req_src->type != JSON_NULL);
            if (has_req && req_src && req_src->type == JSON_OBJECT) {
                json_t *mv = json_obj_get(req_src, "model");
                json_t *pv = json_obj_get(req_src, "provider");
                if (mv && mv->type == JSON_STRING) gw_apis_clean_runtime_core(mv->str_val, 0, 0, 200, rmodel, sizeof(rmodel));
                if (pv && pv->type == JSON_STRING) gw_apis_clean_runtime_core(pv->str_val, 0, 0, 80, rprov, sizeof(rprov));
            }
            json_t *lock_v = json_obj_get(fx, "model_lock");
            const char *lock_s = (lock_v && lock_v->type == JSON_STRING) ? lock_v->str_val : NULL;
            if (!lock_s && rt && rt->type == JSON_OBJECT) {
                json_t *lv2 = json_obj_get(rt, "model_lock");
                lock_s = (lv2 && lv2->type == JSON_STRING) ? lv2->str_val : NULL;
            }
            if (lock_s && *lock_s) gw_apis_clean_runtime_core(lock_s, 0, 0, 32, lock, sizeof(lock));
            snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s|%s", prov, model, src, *rmodel || *rprov ? rmodel : "none", *rprov ? rprov : "none", *lock ? lock : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sanitize_runtime_metadata");
    }
    return 0;
}
