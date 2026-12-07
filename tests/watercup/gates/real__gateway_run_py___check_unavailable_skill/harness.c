/* gate: _check_unavailable_skill decision */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_unavailable_skill_core(const char *slug, const char *declared, const json_t *disabled_set, int optional_slug_matches);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_check_unavailable_skill");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "slug") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "normalized") : NULL;
        const char *slug = (sv && sv->type == JSON_STRING && nv && nv->type == JSON_STRING &&
                            strcmp(sv->str_val, nv->str_val) == 0) ? sv->str_val : NULL;
        int r = gw_unavailable_skill_core(
            slug,
            json_obj_get(fx, "declared") && json_obj_get(fx, "declared")->type == JSON_STRING ? json_obj_get(fx, "declared")->str_val : NULL,
            json_obj_get(fx, "disabled"),
            json_obj_get(fx, "optional_match") && json_obj_get(fx, "optional_match")->type == JSON_BOOL && json_obj_get(fx, "optional_match")->bool_val ? 1 : 0);
        char pack[1024];
        const char *cmd = json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : "";
        if (r == 1) {
            snprintf(pack, sizeof(pack), "The **%s** skill is installed but disabled.\nEnable it with: `hermes skills config`", cmd);
        } else if (r == 2) {
            const char *inst = json_obj_get(fx, "install_name") && json_obj_get(fx, "install_name")->type == JSON_STRING ? json_obj_get(fx, "install_name")->str_val : "";
            snprintf(pack, sizeof(pack), "The **%s** skill is available but not installed.\nInstall it with: `hermes skills install %s`", cmd, inst);
        } else {
            snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_check_unavailable_skill");
    }
    return 0;
}
