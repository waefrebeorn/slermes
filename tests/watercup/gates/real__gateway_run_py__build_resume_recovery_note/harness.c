/* gate: build_resume_recovery_note */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_build_resume_recovery_note_ex(const char *reason, const char *message, bool interactive, const char *record, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_resume_recovery_note");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rn[8192];
        gw_build_resume_recovery_note_ex((json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL), (json_obj_get(fx, "message") && json_obj_get(fx, "message")->type == JSON_STRING ? json_obj_get(fx, "message")->str_val : NULL), (json_obj_get(fx, "interactive") && json_obj_get(fx, "interactive")->type == JSON_BOOL && json_obj_get(fx, "interactive")->bool_val ? 1 : 0),
            (json_obj_get(fx, "record") && json_obj_get(fx, "record")->type == JSON_STRING ? json_obj_get(fx, "record")->str_val : NULL), rn, sizeof(rn));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_resume_recovery_note");
    }
    return 0;
}
