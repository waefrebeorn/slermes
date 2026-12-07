/* gate: _handle_patch_session */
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
        WCUP_BEGIN("_handle_patch_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *body = json_obj_get(fx, "body");
            int get_err = (json_obj_get(fx, "get_err") && json_obj_get(fx, "get_err")->type == JSON_BOOL && json_obj_get(fx, "get_err")->bool_val ? 1 : 0);
            int read_err = 0;
            static const char *allowed[6] = {"title", "end_reason", "pinned", "archived", "hidden", "unread"};
            char unknown[1024] = "";
            const char *bad_flag = NULL;
            if (body && body->type == JSON_OBJECT) {
                for (size_t i = 0; i < body->c.count; i++) {
                    const char *k = body->c.keys[i];
                    int known = 0;
                    for (int ai = 0; ai < 6; ai++) if (strcmp(k, allowed[ai]) == 0) known = 1;
                    if (!known) {
                        if (*unknown) strncat(unknown, ",", sizeof(unknown) - strlen(unknown) - 1);
                        strncat(unknown, k, sizeof(unknown) - strlen(unknown) - 1);
                    }
                }
                static const char *flags[4] = {"pinned", "archived", "hidden", "unread"};
                for (int fi = 0; fi < 4 && !bad_flag; fi++) {
                    json_t *fv = json_obj_get(body, flags[fi]);
                    if (fv && fv->type != JSON_BOOL) bad_flag = flags[fi];
                }
            }
            if (get_err) {
                snprintf(pack, sizeof(pack), "GETERR");
            } else if ((json_obj_get(fx, "read_err") && json_obj_get(fx, "read_err")->type == JSON_BOOL && json_obj_get(fx, "read_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "READERR");
            } else if (*unknown) {
                snprintf(pack, sizeof(pack), "ERR400:unsupported_session_field:Unsupported session fields: %s", unknown);
            } else if (bad_flag) {
                snprintf(pack, sizeof(pack), "ERR400:invalid_session_field:'%s' must be a boolean", bad_flag);
            } else if ((json_obj_get(fx, "store_none") && json_obj_get(fx, "store_none")->type == JSON_BOOL && json_obj_get(fx, "store_none")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "UNAVAIL");
            } else {
                static const char *order[6] = {"title", "archived", "hidden", "pinned", "unread", "end_reason"};
                static const char *call_names[6] = {"set_title", "set_archived", "set_hidden", "set_pinned", "set_read", "end"};
                if (body && body->type == JSON_OBJECT)
                    for (int oi = 0; oi < 6; oi++) {
                        json_t *fv = json_obj_get(body, order[oi]);
                        if (!fv) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, call_names[oi], sizeof(pack) - strlen(pack) - 1);
                    }
            }
            (void)read_err;
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_patch_session");
    }
    return 0;
}
