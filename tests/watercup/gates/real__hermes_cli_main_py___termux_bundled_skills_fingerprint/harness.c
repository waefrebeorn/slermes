/* gate: _termux_bundled_skills_fingerprint */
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
        WCUP_BEGIN("_termux_bundled_skills_fingerprint");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *git_fp = (json_obj_get(fx, "git_fp") && json_obj_get(fx, "git_fp")->type == JSON_STRING ? json_obj_get(fx, "git_fp")->str_val : NULL);
            if (git_fp && *git_fp) snprintf(pack, sizeof(pack), "%s", git_fp);
            else if (!(json_obj_get(fx, "skills_exists") && json_obj_get(fx, "skills_exists")->type == JSON_BOOL && json_obj_get(fx, "skills_exists")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "skills:%s:missing", (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) ? (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) : "");
            else snprintf(pack, sizeof(pack), "skills:%s:MT:%lld", (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) ? (json_obj_get(fx, "identity") && json_obj_get(fx, "identity")->type == JSON_STRING ? json_obj_get(fx, "identity")->str_val : NULL) : "", (long long)(json_obj_get(fx, "skills_size") && json_obj_get(fx, "skills_size")->type == JSON_NUMBER ? json_obj_get(fx, "skills_size")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_termux_bundled_skills_fingerprint");
    }
    return 0;
}
