/* gate: auto_thread_info_for_chat */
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
        WCUP_BEGIN("auto_thread_info_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *info = json_obj_get(fx, "info");
            if (info && info->type == JSON_ARRAY && info->c.count == 2) {
                json_t *a = info->c.items[0];
                json_t *b = info->c.items[1];
                snprintf(pack, sizeof(pack), "%s|%s", (a && a->type == JSON_STRING) ? a->str_val : "", (b && b->type == JSON_STRING) ? b->str_val : "");
            } else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("auto_thread_info_for_chat");
    }
    return 0;
}
