/* gate: _normalize_empty_agent_response */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_normalize_empty_core(const json_t *result, const char *response, int is_overflow, int response_looks_like, int hidden_incomplete, int err_looks_like, int site_code, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_empty_agent_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ne[8192];
        gw_normalize_empty_core(json_obj_get(fx, "result"), (json_obj_get(fx, "response") && json_obj_get(fx, "response")->type == JSON_STRING ? json_obj_get(fx, "response")->str_val : NULL),
            (json_obj_get(fx, "overflow") && json_obj_get(fx, "overflow")->type == JSON_BOOL && json_obj_get(fx, "overflow")->bool_val ? 1 : 0), (json_obj_get(fx, "resp_looks") && json_obj_get(fx, "resp_looks")->type == JSON_BOOL && json_obj_get(fx, "resp_looks")->bool_val ? 1 : 0), (json_obj_get(fx, "hidden") && json_obj_get(fx, "hidden")->type == JSON_BOOL && json_obj_get(fx, "hidden")->bool_val ? 1 : 0), (json_obj_get(fx, "err_looks") && json_obj_get(fx, "err_looks")->type == JSON_BOOL && json_obj_get(fx, "err_looks")->bool_val ? 1 : 0), (json_obj_get(fx, "site_code") && json_obj_get(fx, "site_code")->type == JSON_BOOL && json_obj_get(fx, "site_code")->bool_val ? 1 : 0),
            ne, sizeof(ne));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", ne);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_empty_agent_response");
    }
    return 0;
}
