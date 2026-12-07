/* gate: _apply_descriptor */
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
        WCUP_BEGIN("_apply_descriptor");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *dialect = (json_obj_get(fx, "markdown_dialect") && json_obj_get(fx, "markdown_dialect")->type == JSON_STRING ? json_obj_get(fx, "markdown_dialect")->str_val : NULL);
            int code_blocks = dialect && strcmp(dialect, "") != 0 && strcmp(dialect, "plain") != 0;
            snprintf(pack, sizeof(pack), "%lld|%s|%s", (long long)(json_obj_get(fx, "max_len") && json_obj_get(fx, "max_len")->type == JSON_NUMBER ? json_obj_get(fx, "max_len")->num_val : 0), code_blocks ? "True" : "False", (json_obj_get(fx, "supports_inchannel") && json_obj_get(fx, "supports_inchannel")->type == JSON_BOOL && json_obj_get(fx, "supports_inchannel")->bool_val ? "True" : "False"));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_descriptor");
    }
    return 0;
}
