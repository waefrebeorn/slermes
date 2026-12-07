/* gate: _default_system_service_user */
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
        WCUP_BEGIN("_default_system_service_user");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *keys[3] = {"SUDO_USER", "USER", "LOGNAME"};
            json_t *env = json_obj_get(fx, "env");
            const char *found = NULL;
            for (int i = 0; i < 3 && !found; i++) {
                json_t *v = env ? json_obj_get(env, keys[i]) : NULL;
                if (!v || v->type != JSON_STRING) continue;
                const char *s = v->str_val;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l == 0) continue;
                char buf[256];
                if (l >= sizeof(buf)) l = sizeof(buf) - 1;
                memcpy(buf, s, l);
                buf[l] = '\0';
                if (strcmp(buf, "root") != 0) { snprintf(pack, sizeof(pack), "%s", buf); found = buf; }
            }
            if (!found) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_default_system_service_user");
    }
    return 0;
}
