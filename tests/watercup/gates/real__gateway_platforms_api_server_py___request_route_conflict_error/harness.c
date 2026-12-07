/* gate: _request_route_conflict_error */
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
        WCUP_BEGIN("_request_route_conflict_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *route = json_obj_get(fx, "route");
            const char *req_prov = (json_obj_get(fx, "requested_provider") && json_obj_get(fx, "requested_provider")->type == JSON_STRING ? json_obj_get(fx, "requested_provider")->str_val : NULL);
            char rp_buf[256] = "";
            const char *rp = NULL;
            if (req_prov) {
                const char *s = req_prov;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l > 0) { size_t cl = l < sizeof(rp_buf) - 1 ? l : sizeof(rp_buf) - 1; memcpy(rp_buf, s, cl); rp_buf[cl] = '\0'; rp = rp_buf; }
            }
            if (!rp || !route || route->type != JSON_OBJECT || (json_obj_get(fx, "has_override") && json_obj_get(fx, "has_override")->type == JSON_BOOL && json_obj_get(fx, "has_override")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                json_t *rp_v = json_obj_get(route, "provider");
                json_t *rk_v = json_obj_get(route, "api_key");
                json_t *rb_v = json_obj_get(route, "base_url");
                const char *rprov = (rp_v && rp_v->type == JSON_STRING && *rp_v->str_val) ? rp_v->str_val : NULL;
                int has_cred = (rk_v && rk_v->type == JSON_STRING && *rk_v->str_val) || (rb_v && rb_v->type == JSON_STRING && *rb_v->str_val);
                const char *alias = (json_obj_get(fx, "requested_model") && json_obj_get(fx, "requested_model")->type == JSON_STRING ? json_obj_get(fx, "requested_model")->str_val : NULL);
                char alias_buf[256];
                snprintf(alias_buf, sizeof(alias_buf), "%s", (alias && *alias) ? alias : "requested model");
                if (rprov && strcmp(rp, rprov) != 0) {
                    snprintf(pack, sizeof(pack), "Model route '%s' is pinned to provider '%s'. Remove 'provider' or use '%s'.", alias_buf, rprov, rprov);
                } else if (!rprov && has_cred) {
                    snprintf(pack, sizeof(pack), "Model route '%s' pins route credentials/base_url. Do not combine it with an explicit 'provider'.", alias_buf);
                } else {
                    snprintf(pack, sizeof(pack), "none");
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_request_route_conflict_error");
    }
    return 0;
}
