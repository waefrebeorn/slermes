/* gate: prefers_fresh_final_streaming */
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
        WCUP_BEGIN("prefers_fresh_final_streaming");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *content = (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL);
            int any_true = (json_obj_get(fx, "hint_true") && json_obj_get(fx, "hint_true")->type == JSON_BOOL && json_obj_get(fx, "hint_true")->bool_val ? 1 : 0);
            int has_url = content && (strstr(content, "https://") || strstr(content, "http://"));
            snprintf(pack, sizeof(pack), "%d", (any_true && has_url) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("prefers_fresh_final_streaming");
    }
    return 0;
}
