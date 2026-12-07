/* gate: _ensure_windows_gateway_venv_imports */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_venv_core(int committed, int any_match, int project_present, const char *project_root, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_windows_gateway_venv_imports");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char vc[1024];
        gw_venv_core((json_obj_get(fx, "committed") && json_obj_get(fx, "committed")->type == JSON_BOOL && json_obj_get(fx, "committed")->bool_val ? 1 : 0), (json_obj_get(fx, "any_match") && json_obj_get(fx, "any_match")->type == JSON_BOOL && json_obj_get(fx, "any_match")->bool_val ? 1 : 0), (json_obj_get(fx, "project_present") && json_obj_get(fx, "project_present")->type == JSON_BOOL && json_obj_get(fx, "project_present")->bool_val ? 1 : 0), (json_obj_get(fx, "project_root") && json_obj_get(fx, "project_root")->type == JSON_STRING ? json_obj_get(fx, "project_root")->str_val : NULL), vc, sizeof(vc));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", vc[0] ? "inserted" : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_windows_gateway_venv_imports");
    }
    return 0;
}
