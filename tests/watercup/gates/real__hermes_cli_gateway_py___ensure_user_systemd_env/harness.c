/* gate: _ensure_user_systemd_env */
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
        WCUP_BEGIN("_ensure_user_systemd_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            long long uid = (long long)(json_obj_get(fx, "uid") && json_obj_get(fx, "uid")->type == JSON_NUMBER ? json_obj_get(fx, "uid")->num_val : 0.0);
            const char *xdg_in = (json_obj_get(fx, "xdg_in") && json_obj_get(fx, "xdg_in")->type == JSON_STRING ? json_obj_get(fx, "xdg_in")->str_val : NULL);
            json_t *ours = json_obj_get(fx, "ours");
            json_t *bus_exists = json_obj_get(fx, "bus_exists");
            char own[64];
            snprintf(own, sizeof(own), "/run/user/%lld", uid);
            const char *cur = xdg_in && *xdg_in ? xdg_in : own;
            /* ours check: membership in fixture list */
            int cur_ours = 0, own_ours = 0;
            if (ours && ours->type == JSON_ARRAY)
                for (size_t i = 0; i < ours->c.count; i++) {
                    json_t *ev = ours->c.items[i];
                    if (!ev || ev->type != JSON_STRING) continue;
                    if (!strcmp(ev->str_val, cur)) cur_ours = 1;
                    if (!strcmp(ev->str_val, own)) own_ours = 1;
                }
            const char *xdg = cur;
            if ((!xdg_in || !*xdg_in || !cur_ours) && own_ours) xdg = own;
            const char *db = "";
            char dbbuf[256];
            if ((json_obj_get(fx, "bus_exists") && json_obj_get(fx, "bus_exists")->type == JSON_BOOL && json_obj_get(fx, "bus_exists")->bool_val ? 1 : 0)) {
                snprintf(dbbuf, sizeof(dbbuf), "unix:path=%s/bus", xdg);
                db = dbbuf;
            }
            snprintf(pack, sizeof(pack), "%s|%s", xdg, db);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_user_systemd_env");
    }
    return 0;
}
