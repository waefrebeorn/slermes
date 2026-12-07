/* gate: _capture_scope */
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
        WCUP_BEGIN("_capture_scope");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            const char *chat = (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL);
            if (chat && *chat) {
                json_t *pre = json_obj_get(fx, "preexisting");
                const char *plat_new = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
                const char *pre_plat = (pre && json_obj_get(pre, "platform") && json_obj_get(pre, "platform")->type == JSON_STRING) ? json_obj_get(pre, "platform")->str_val : NULL;
                const char *pre_user = (pre && json_obj_get(pre, "user_id") && json_obj_get(pre, "user_id")->type == JSON_STRING) ? json_obj_get(pre, "user_id")->str_val : NULL;
                const char *pre_scope = (pre && json_obj_get(pre, "scope_id") && json_obj_get(pre, "scope_id")->type == JSON_STRING) ? json_obj_get(pre, "scope_id")->str_val : NULL;
                const char *user_new = (json_obj_get(fx, "user_id") && json_obj_get(fx, "user_id")->type == JSON_STRING ? json_obj_get(fx, "user_id")->str_val : NULL);
                const char *scope_new = (json_obj_get(fx, "scope_id") && json_obj_get(fx, "scope_id")->type == JSON_STRING ? json_obj_get(fx, "scope_id")->str_val : NULL);
                int fill_only = (json_obj_get(fx, "fill_only") && json_obj_get(fx, "fill_only")->type == JSON_BOOL && json_obj_get(fx, "fill_only")->bool_val) ? 1 : 0;
                const char *fin_plat = (plat_new && strcmp(plat_new, "relay") != 0) ? (fill_only && pre_plat && *pre_plat ? pre_plat : plat_new) : pre_plat;
                const char *fin_user = (fill_only && pre_user && *pre_user) ? pre_user : (user_new && *user_new ? user_new : pre_user);
                const char *fin_scope = (fill_only && pre_scope && *pre_scope) ? pre_scope : (scope_new && *scope_new ? scope_new : pre_scope);
                const char *names[3] = {"platform", "user", "scope"};
                const char *finals[3] = {fin_plat, fin_user, fin_scope};
                for (int i = 0; i < 3; i++) {
                    if (!finals[i] || !*finals[i]) continue;
                    if (*pack) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                    char seg[512];
                    snprintf(seg, sizeof(seg), "%s=%s", names[i], finals[i]);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_capture_scope");
    }
    return 0;
}
