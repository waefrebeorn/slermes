/* gate: _read_process_cmdline */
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
        WCUP_BEGIN("_read_process_cmdline");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *parts = json_obj_get(fx, "cmdline_parts");
            if ((json_obj_get(fx, "psutil_raises") && json_obj_get(fx, "psutil_raises")->type == JSON_BOOL && json_obj_get(fx, "psutil_raises")->bool_val ? 1 : 0) || !parts || parts->type != JSON_ARRAY || parts->c.count == 0) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                pack[0] = '\0';
                for (size_t i = 0; i < parts->c.count; i++) {
                    json_t *pv = parts->c.items[i];
                    if (!pv || pv->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, " ", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, pv->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_process_cmdline");
    }
    return 0;
}
