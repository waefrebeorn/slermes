/* gate: _scan_gateway_pids */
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
        WCUP_BEGIN("_scan_gateway_pids");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            const char *output = (json_obj_get(fx, "ps_output") && json_obj_get(fx, "ps_output")->type == JSON_STRING ? json_obj_get(fx, "ps_output")->str_val : NULL);
            json_t *owner_map = json_obj_get(fx, "owner_homes");
            json_t *other_users = json_obj_get(fx, "other_users");
            if (output) {
                const char *p = output;
                while (*p) {
                    const char *eol = strchr(p, '\n');
                    size_t len = eol ? (size_t)(eol - p) : strlen(p);
                    char linebuf[1024];
                    if (len >= sizeof(linebuf)) len = sizeof(linebuf) - 1;
                    memcpy(linebuf, p, len);
                    linebuf[len] = '\0';
                    char *s = linebuf;
                    while (*s && isspace((unsigned char)*s)) s++;
                    if (*s && !strstr(s, "grep")) {
                        char *endp = NULL;
                        long long pid = strtoll(s, &endp, 10);
                        if (endp != s) {
                            const char *cmd = endp;
                            while (*cmd && isspace((unsigned char)*cmd)) cmd++;
                            int looks = strstr(cmd, "gateway run") != NULL;
                            int other = 0;
                            if (other_users && other_users->type == JSON_ARRAY)
                                for (size_t k = 0; k < other_users->c.count; k++) {
                                    json_t *ov = other_users->c.items[k];
                                    if (ov && ov->type == JSON_NUMBER && (long long)ov->num_val == pid) other = 1;
                                }
                            int profile_ok = 1;
                            {
                                const char *pf = strstr(cmd, "--profile");
                                if (pf) {
                                    const char *q = pf + 9;
                                    while (*q && isspace((unsigned char)*q)) q++;
                                    if (*q == '=') q++;
                                    char prof[64] = "";
                                    size_t pi = 0;
                                    while (*q && !isspace((unsigned char)*q) && pi < sizeof(prof) - 1) prof[pi++] = *q++;
                                    prof[pi] = '\0';
                                    if (strcmp(prof, "default") != 0) profile_ok = 0;
                                }
                            }
                            int home_ok = 1;
                            if (profile_ok && !strstr(cmd, "HERMES_HOME=")) {
                                char key[32];
                                snprintf(key, sizeof(key), "%lld", pid);
                                json_t *oh = owner_map ? json_obj_get(owner_map, key) : NULL;
                                if (oh && oh->type == JSON_STRING) home_ok = strcmp(oh->str_val, "/home/u/.hermes") == 0;
                                else home_ok = 0;
                            }
                            if (looks && !other && profile_ok && home_ok && pid != 9999) {
                                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                                char seg[32];
                                snprintf(seg, sizeof(seg), "%lld", pid);
                                strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                            }
                        }
                    }
                    p = eol ? eol + 1 : p + len;
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_scan_gateway_pids");
    }
    return 0;
}
