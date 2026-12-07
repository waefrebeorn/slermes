/* gate: set_runtime_main */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void aux__set_runtime_main_ctx(const char *provider, const char *model, const char *base_url, const char *api_key, const char *api_mode, const char *auth_mode);
extern char *aux__runtime_main_value(const char *field);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("set_runtime_main");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        aux__set_runtime_main_ctx((json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL), (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL), (json_obj_get(fx, "base_url") && json_obj_get(fx, "base_url")->type == JSON_STRING ? json_obj_get(fx, "base_url")->str_val : NULL), (json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL), (json_obj_get(fx, "api_mode") && json_obj_get(fx, "api_mode")->type == JSON_STRING ? json_obj_get(fx, "api_mode")->str_val : NULL), (json_obj_get(fx, "auth_mode") && json_obj_get(fx, "auth_mode")->type == JSON_STRING ? json_obj_get(fx, "auth_mode")->str_val : NULL));
        char *rr = aux__runtime_main_value("provider");
        char *rm = aux__runtime_main_value("model");
        char pack[512];
        snprintf(pack, sizeof(pack), "%s|%s", rr ? rr : "", rm ? rm : "");
        free(rr); free(rm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("set_runtime_main");
    }
    return 0;
}
