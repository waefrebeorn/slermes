/* gate: _raise_user_systemd_unavailable */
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
        WCUP_BEGIN("_raise_user_systemd_unavailable");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            const char *reason = (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL);
            const char *hint = (json_obj_get(fx, "fix_hint") && json_obj_get(fx, "fix_hint")->type == JSON_STRING ? json_obj_get(fx, "fix_hint")->str_val : NULL);
            snprintf(pack, sizeof(pack), "%s\n  systemctl --user cannot reach the user D-Bus session in this shell.\n\n  To fix:\n%s\n\n  Alternative: run the gateway in the foreground (stays up until\n  you exit / close the terminal):\n    slermes gateway run", reason ? reason : "", hint ? hint : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_raise_user_systemd_unavailable");
    }
    return 0;
}
