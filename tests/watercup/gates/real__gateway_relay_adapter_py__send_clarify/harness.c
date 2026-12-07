/* gate: send_clarify */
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
        WCUP_BEGIN("send_clarify");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *q = (json_obj_get(fx, "question") && json_obj_get(fx, "question")->type == JSON_STRING ? json_obj_get(fx, "question")->str_val : NULL);
            if (!(json_obj_get(fx, "choices") && json_obj_get(fx, "choices")->type == JSON_ARRAY && json_obj_get(fx, "choices")->c.count > 0) || !(json_obj_get(fx, "supports_prompt_op") && json_obj_get(fx, "supports_prompt_op")->type == JSON_BOOL && json_obj_get(fx, "supports_prompt_op")->bool_val)) {
                snprintf(pack, sizeof(pack), "fallback|%d", q && strstr(q, "Pick") ? 1 : 0);
            } else {
                snprintf(pack, sizeof(pack), "minted|True");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_clarify");
    }
    return 0;
}
