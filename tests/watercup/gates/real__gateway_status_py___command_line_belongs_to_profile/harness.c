/* gate: _command_line_belongs_to_profile */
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
        WCUP_BEGIN("_command_line_belongs_to_profile");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *cmd = (json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL);
            const char *prof = (json_obj_get(fx, "profile_name") && json_obj_get(fx, "profile_name")->type == JSON_STRING ? json_obj_get(fx, "profile_name")->str_val : NULL);
            int out = 0;
            if (cmd) {
                char buf[1024];
                snprintf(buf, sizeof(buf), "%s", cmd);
                for (char *p = buf; *p; p++) *p = (char)tolower((unsigned char)*p);
                if (prof && strcmp(prof, "default") != 0) {
                    char needle[128];
                    snprintf(needle, sizeof(needle), "--profile %s", prof);
                    char needle2[128];
                    snprintf(needle2, sizeof(needle2), "--profile=%s", prof);
                    out = strstr(buf, needle) || strstr(buf, needle2);
                } else {
                    {
                    const char *pv = NULL;
                    char pbuf[128] = "";
                    const char *pf = strstr(buf, "--profile");
                    if (pf) {
                        const char *q = pf + 9;
                        while (*q && isspace((unsigned char)*q)) q++;
                        if (*q == '=') q++;
                        size_t pi = 0;
                        while (*q && !isspace((unsigned char)*q) && pi < sizeof(pbuf) - 1) pbuf[pi++] = *q++;
                        pbuf[pi] = '\0';
                        pv = pbuf;
                    }
                    out = !pv || !strcmp(pv, "default");
                }
                }
            }
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_command_line_belongs_to_profile");
    }
    return 0;
}
