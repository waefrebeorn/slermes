/* gate: cmd_webhook */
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
        WCUP_BEGIN("cmd_webhook");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *tag = (json_obj_get(fx, "tag") && json_obj_get(fx, "tag")->type == JSON_STRING ? json_obj_get(fx, "tag")->str_val : NULL);
            json_t *rcv = json_obj_get(fx, "rc");
            char rcs[64];
            if (rcv && rcv->type == JSON_NUMBER) snprintf(rcs, sizeof(rcs), "%lld", (long long)rcv->num_val);
            else snprintf(rcs, sizeof(rcs), "%s", "None");
            if (1) snprintf(pack, sizeof(pack), "called:%s|%s", tag ? tag : "", rcs);
            else snprintf(pack, sizeof(pack), "called:%s|None", tag ? tag : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_webhook");
    }
    return 0;
}
