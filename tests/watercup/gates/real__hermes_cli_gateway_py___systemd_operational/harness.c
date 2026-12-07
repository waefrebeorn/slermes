/* gate: _systemd_operational */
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
        WCUP_BEGIN("_systemd_operational");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "raise_runtime") && json_obj_get(fx, "raise_runtime")->type == JSON_BOOL && json_obj_get(fx, "raise_runtime")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "0");
            } else {
                const char *out = (json_obj_get(fx, "stdout") && json_obj_get(fx, "stdout")->type == JSON_STRING ? json_obj_get(fx, "stdout")->str_val : NULL);
                char buf[256] = "";
                if (out) {
                    const char *s = out;
                    while (*s && isspace((unsigned char)*s)) s++;
                    size_t l = strlen(s);
                    while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                    if (l >= sizeof(buf)) l = sizeof(buf) - 1;
                    memcpy(buf, s, l);
                    buf[l] = '\0';
                    for (size_t i = 0; buf[i]; i++) buf[i] = (char)tolower((unsigned char)buf[i]);
                }
                int ok = !strcmp(buf, "running") || !strcmp(buf, "degraded") || !strcmp(buf, "starting") || !strcmp(buf, "initializing");
                snprintf(pack, sizeof(pack), "%d", ok);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_systemd_operational");
    }
    return 0;
}
