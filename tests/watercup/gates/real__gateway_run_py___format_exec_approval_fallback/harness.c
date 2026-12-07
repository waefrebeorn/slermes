/* gate: _format_exec_approval_fallback */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_format_exec_approval_fallback(const char *command, const char *description, const char *command_prefix, int allow_permanent, int allow_session, int smart_denied, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_exec_approval_fallback");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ef[8192];
        gw_format_exec_approval_fallback((json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL), (json_obj_get(fx, "description") && json_obj_get(fx, "description")->type == JSON_STRING ? json_obj_get(fx, "description")->str_val : NULL), (json_obj_get(fx, "prefix") && json_obj_get(fx, "prefix")->type == JSON_STRING ? json_obj_get(fx, "prefix")->str_val : NULL),
            (json_obj_get(fx, "allow_permanent") && json_obj_get(fx, "allow_permanent")->type == JSON_BOOL && json_obj_get(fx, "allow_permanent")->bool_val ? 1 : 0), (json_obj_get(fx, "allow_session") && json_obj_get(fx, "allow_session")->type == JSON_BOOL && json_obj_get(fx, "allow_session")->bool_val ? 1 : 0), (json_obj_get(fx, "smart_denied") && json_obj_get(fx, "smart_denied")->type == JSON_BOOL && json_obj_get(fx, "smart_denied")->bool_val ? 1 : 0), ef, sizeof(ef));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", ef);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_exec_approval_fallback");
    }
    return 0;
}
