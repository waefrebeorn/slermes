/* gate: _summarize_tool_result_unguarded */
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
        WCUP_BEGIN("_summarize_tool_result_unguarded");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            const char *name = (json_obj_get(fx, "tool_name") && json_obj_get(fx, "tool_name")->type == JSON_STRING ? json_obj_get(fx, "tool_name")->str_val : NULL);
            const char *content = (json_obj_get(fx, "tool_content") && json_obj_get(fx, "tool_content")->type == JSON_STRING ? json_obj_get(fx, "tool_content")->str_val : NULL);
            snprintf(pack, sizeof(pack), "[%s] (%lld chars result)", name ? name : "", content ? (long long)strlen(content) : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_summarize_tool_result_unguarded");
    }
    return 0;
}
