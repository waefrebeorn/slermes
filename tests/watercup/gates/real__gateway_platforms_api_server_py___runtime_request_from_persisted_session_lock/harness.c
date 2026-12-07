/* gate: _runtime_request_from_persisted_session_lock */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_runtime_request_from_persisted_session_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *sess = json_obj_get(fx, "session");
            int is_dict = sess && sess->type == JSON_OBJECT;
            json_t *lockcfg = json_obj_get(fx, "lock_config");
            int confirmed = 0;
            const char *lmodel = NULL;
            const char *lprov = NULL;
            const char *lroute_src = NULL;
            if (lockcfg && lockcfg->type == JSON_OBJECT) {
                json_t *cf = json_obj_get(lockcfg, "confirmed");
                if (cf && cf->type == JSON_BOOL && cf->bool_val) confirmed = 1;
                json_t *mv = json_obj_get(lockcfg, "model");
                json_t *pv = json_obj_get(lockcfg, "provider");
                json_t *rv = json_obj_get(lockcfg, "route_source");
                if (mv && mv->type == JSON_STRING) lmodel = mv->str_val;
                if (pv && pv->type == JSON_STRING) lprov = pv->str_val;
                if (rv && rv->type == JSON_STRING) lroute_src = rv->str_val;
            }
            int has_ids = (lmodel && *lmodel) || (lprov && *lprov);
            if (!is_dict || !confirmed || !has_ids) {
                snprintf(pack, sizeof(pack), "none");
            } else if (lroute_src && strcmp(lroute_src, "model_routes") == 0) {
                snprintf(pack, sizeof(pack), "%s|%s|%s|session_model_lock", lmodel ? lmodel : "", lprov ? lprov : "", (json_obj_get(fx, "resolved_model") && json_obj_get(fx, "resolved_model")->type == JSON_STRING ? json_obj_get(fx, "resolved_model")->str_val : NULL) ? (json_obj_get(fx, "resolved_model") && json_obj_get(fx, "resolved_model")->type == JSON_STRING ? json_obj_get(fx, "resolved_model")->str_val : NULL) : "none");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s|session_model_lock", lmodel ? lmodel : "", lprov ? lprov : "", lmodel && *lmodel ? (const char *)lmodel : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_request_from_persisted_session_lock");
    }
    return 0;
}
