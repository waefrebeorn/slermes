/* gate: _session_runtime_request_from_body */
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
        WCUP_BEGIN("_session_runtime_request_from_body");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *body = json_obj_get(fx, "body");
            char raw_model[512] = "", raw_provider[512] = "";
            if (body && body->type == JSON_OBJECT) {
                json_t *mv = json_obj_get(body, "model");
                if (!mv || mv->type == JSON_NULL || (mv->type == JSON_STRING && !*mv->str_val)) mv = json_obj_get(body, "model_id");
                if (mv && mv->type == JSON_STRING) gw_apis_clean_runtime_core(mv->str_val, 0, 0, 200, raw_model, sizeof(raw_model));
                json_t *pv = json_obj_get(body, "provider");
                if (!pv || pv->type == JSON_NULL || (pv->type == JSON_STRING && !*pv->str_val)) pv = json_obj_get(body, "provider_id");
                if (pv && pv->type == JSON_STRING) gw_apis_clean_runtime_core(pv->str_val, 0, 0, 80, raw_provider, sizeof(raw_provider));
            }
            char split_out[1024];
            extern void gw_apis_split_provider_core(const char *model, char *out, size_t out_size);
            gw_apis_split_provider_core(raw_model, split_out, sizeof(split_out));
            char *bar = strchr(split_out, '|');
            char split_model[512] = "";
            char split_prov[256] = "";
            if (bar) {
                size_t pl = bar - split_out;
                memcpy(split_prov, split_out, pl < sizeof(split_prov) ? pl : sizeof(split_prov) - 1);
                snprintf(split_model, sizeof(split_model), "%s", bar + 1);
            }
            const char *provider = *raw_provider ? raw_provider : split_prov;
            const char *model_c = *split_model ? split_model : raw_model;
            const char *route_model = (json_obj_get(fx, "route_model") && json_obj_get(fx, "route_model")->type == JSON_STRING ? json_obj_get(fx, "route_model")->str_val : NULL);
            const char *route_prov = (json_obj_get(fx, "route_provider") && json_obj_get(fx, "route_provider")->type == JSON_STRING ? json_obj_get(fx, "route_provider")->str_val : NULL);
            int has_route = route_model && *route_model;
            char model_buf[512];
            snprintf(model_buf, sizeof(model_buf), "%s", model_c);
            const char *my_model = (json_obj_get(fx, "my_model") && json_obj_get(fx, "my_model")->type == JSON_STRING ? json_obj_get(fx, "my_model")->str_val : NULL);
            if (my_model && strcmp(model_buf, my_model) == 0) model_buf[0] = '\0';
            const char *route_source;
            const char *route_model_out;
            char route_buf[512] = "";
            if (has_route) {
                route_source = "model_routes";
                route_model_out = route_model;
                if (route_prov && *route_prov) snprintf(route_buf, sizeof(route_buf), "%s", route_prov);
            } else if (*model_buf) {
                route_source = "raw_request";
                route_model_out = model_buf;
                if (*provider) snprintf(route_buf, sizeof(route_buf), "%s", provider);
            } else {
                route_source = "global";
                route_model_out = "none";
            }
            snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s|%s", provider, *model_buf ? model_buf : "none", raw_model, route_source, route_model_out ? route_model_out : "none", *route_buf ? route_buf : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_runtime_request_from_body");
    }
    return 0;
}
