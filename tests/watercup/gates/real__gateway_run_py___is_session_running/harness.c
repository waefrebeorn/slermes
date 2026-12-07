/* gate: _is_session_running */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_running_items_core(const json_t *entries, int filter_sentinel, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_session_running");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ri[4096];
        gw_running_items_core(json_obj_get(fx, "entries"), 0, ri, sizeof(ri));
        /* _is_session_running(key): pack 1 iff key in items */
        char pack[16];
        {
            const char *want = json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : "";
            int found = 0;
            char tmp[4096];
            snprintf(tmp, sizeof(tmp), "%s", ri);
            char *save = NULL;
            for (char *tok = strtok_r(tmp, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
                char *eq = strchr(tok, '=');
                if (eq) *eq = '\0';
                if (strcmp(tok, want) == 0) found = 1;
            }
            snprintf(pack, sizeof(pack), "%d", found);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_session_running");
    }
    return 0;
}
