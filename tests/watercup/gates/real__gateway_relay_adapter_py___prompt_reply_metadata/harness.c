/* gate: _prompt_reply_metadata */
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
        WCUP_BEGIN("_prompt_reply_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *thr = (json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL);
            if (thr && *thr) snprintf(pack, sizeof(pack), "_interim_send=True|thread_id=%s", thr);
            else snprintf(pack, sizeof(pack), "_interim_send=True");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prompt_reply_metadata");
    }
    return 0;
}
