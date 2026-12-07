/* gate: _planned_restart_notification_pending */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_planned_restart_notification_pending");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mp[1024];
        snprintf(mp, sizeof(mp), "%s/.restart_pending.json", json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : "");
        {
            char dirtmp[1024];
            snprintf(dirtmp, sizeof(dirtmp), "%s", json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : "");
            for (char *q = dirtmp + 1; *q; q++) {
                if (*q == '/') { *q = '\0'; mkdir(dirtmp); *q = '/'; }
            }
            mkdir(dirtmp);
            int want_marker = json_obj_get(fx, "marker") && json_obj_get(fx, "marker")->type == JSON_BOOL && json_obj_get(fx, "marker")->bool_val ? 1 : 0;
            if (want_marker) {
                FILE *mf = fopen(mp, "w");
                if (mf) { fputs("{}", mf); fclose(mf); }
            } else {
                remove(mp);
            }
        }
        int r = gw_restart_pending_core(mp);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_planned_restart_notification_pending");
    }
    return 0;
}
