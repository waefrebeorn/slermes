/* gate: print_legacy_unit_warning */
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
        WCUP_BEGIN("print_legacy_unit_warning");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *legacy = json_obj_get(fx, "legacy");
            int n = (legacy && legacy->type == JSON_ARRAY) ? (int)legacy->c.count : 0;
            if (n > 0) {
                strncat(pack, "Legacy Hermes gateway unit(s) detected from an older install:", sizeof(pack) - strlen(pack) - 1);
                for (int i = 0; i < n; i++) {
                    json_t *e = legacy->c.items[i];
                    const char *path = (e && e->type == JSON_OBJECT && json_obj_get(e, "path") && json_obj_get(e, "path")->type == JSON_STRING) ? json_obj_get(e, "path")->str_val : "";
                    int issys = (e && json_obj_get(e, "is_system") && json_obj_get(e, "is_system")->type == JSON_BOOL && json_obj_get(e, "is_system")->bool_val) ? 1 : 0;
                    char seg[1024];
                    snprintf(seg, sizeof(seg), "|    %s  (%s scope)", path, issys ? "system" : "user");
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
                strncat(pack, "|  These run alongside the current hermes-gateway service and", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|  cause SIGTERM flap loops \xe2\x80\x94 both try to use the same bot token.", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|  Remove them with:", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|    slermes gateway migrate-legacy", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("print_legacy_unit_warning");
    }
    return 0;
}
