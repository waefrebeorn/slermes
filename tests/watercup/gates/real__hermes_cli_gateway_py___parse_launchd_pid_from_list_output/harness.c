/* gate: _parse_launchd_pid_from_list_output */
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
        WCUP_BEGIN("_parse_launchd_pid_from_list_output");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *output = (json_obj_get(fx, "output") && json_obj_get(fx, "output")->type == JSON_STRING ? json_obj_get(fx, "output")->str_val : NULL);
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
                    if ((!strncmp(s, "\"PID\"", 5) || !strncmp(s, "PID", 3)) && strchr(s, '=')) {
                        char *eq = strchr(s, '=') + 1;
                        while (*eq && isspace((unsigned char)*eq)) eq++;
                        size_t vl = strlen(eq);
                        while (vl > 0 && (eq[vl - 1] == ';' || isspace((unsigned char)eq[vl - 1]))) eq[--vl] = '\0';
                        while (vl > 0 && eq[0] == '"') { memmove(eq, eq + 1, vl); vl--; }
                        while (vl > 0 && eq[vl - 1] == '"') eq[--vl] = '\0';
                        found = atoll(eq);
                    }
                    p = eol ? eol + 1 : p + len;
                }
            }
            snprintf(pack, sizeof(pack), "%lld", found > 0 ? found : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_launchd_pid_from_list_output");
    }
    return 0;
}
