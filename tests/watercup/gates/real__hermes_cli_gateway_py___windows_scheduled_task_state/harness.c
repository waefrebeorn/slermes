/* gate: _windows_scheduled_task_state */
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
        WCUP_BEGIN("_windows_scheduled_task_state");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "is_windows") && json_obj_get(fx, "is_windows")->type == JSON_BOOL && json_obj_get(fx, "is_windows")->bool_val ? 1 : 0) || (json_obj_get(fx, "no_powershell") && json_obj_get(fx, "no_powershell")->type == JSON_BOOL && json_obj_get(fx, "no_powershell")->bool_val ? 1 : 0) || (json_obj_get(fx, "raise_os") && json_obj_get(fx, "raise_os")->type == JSON_BOOL && json_obj_get(fx, "raise_os")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "none");
            } else if ((json_obj_get(fx, "returncode") && json_obj_get(fx, "returncode")->type == JSON_NUMBER ? json_obj_get(fx, "returncode")->num_val : 0.0) != 0) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                const char *out = (json_obj_get(fx, "stdout") && json_obj_get(fx, "stdout")->type == JSON_STRING ? json_obj_get(fx, "stdout")->str_val : NULL);
                const char *s = out ? out : "";
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l == 0) snprintf(pack, sizeof(pack), "none");
                else { char buf[256]; if (l >= sizeof(buf)) l = sizeof(buf) - 1; memcpy(buf, s, l); buf[l] = '\0'; snprintf(pack, sizeof(pack), "%s", buf); }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_windows_scheduled_task_state");
    }
    return 0;
}
