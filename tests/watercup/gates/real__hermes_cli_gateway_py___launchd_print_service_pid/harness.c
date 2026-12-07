/* gate: _launchd_print_service_pid */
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
        WCUP_BEGIN("_launchd_print_service_pid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            long long rc = (long long)(json_obj_get(fx, "returncode") && json_obj_get(fx, "returncode")->type == JSON_NUMBER ? json_obj_get(fx, "returncode")->num_val : 0.0);
            if ((json_obj_get(fx, "raise_fnf") && json_obj_get(fx, "raise_fnf")->type == JSON_BOOL && json_obj_get(fx, "raise_fnf")->bool_val ? 1 : 0) || rc != 0) {
                snprintf(pack, sizeof(pack), "False|none");
            } else {
                const char *output = (json_obj_get(fx, "stdout") && json_obj_get(fx, "stdout")->type == JSON_STRING ? json_obj_get(fx, "stdout")->str_val : NULL);
                long long found = 0;
                if (output) {
                    const char *p = output;
                    while (*p && !found) {
                        const char *eol = strchr(p, '\n');
                        size_t len = eol ? (size_t)(eol - p) : strlen(p);
                        char linebuf[1024];
                        if (len >= sizeof(linebuf)) len = sizeof(linebuf) - 1;
                        memcpy(linebuf, p, len);
                        linebuf[len] = '\0';
                        char *s = linebuf;
                        while (*s && isspace((unsigned char)*s)) s++;
                        if (!strncmp(s, "pid = ", 6)) found = atoll(s + 6);
                        p = eol ? eol + 1 : p + len;
                    }
                }
                snprintf(pack, sizeof(pack), "True|%lld", found > 0 ? found : 0);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_launchd_print_service_pid");
    }
    return 0;
}
