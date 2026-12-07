/* gate: _coalesce_session_name_args */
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
        WCUP_BEGIN("_coalesce_session_name_args");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *argv = json_obj_get(fx, "argv");
            static const char *subs[8] = {"chat", "gateway", "status", "model", "setup", "cron", "config", "doctor"};
            if (argv && argv->type == JSON_ARRAY) {
                size_t i = 0;
                while (i < argv->c.count) {
                    json_t *tv = argv->c.items[i];
                    const char *tok = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
                    if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                    if (!strcmp(tok, "-c") || !strcmp(tok, "--continue") || !strcmp(tok, "-r") || !strcmp(tok, "--resume")) {
                        strncat(pack, tok, sizeof(pack) - strlen(pack) - 1);
                        i++;
                        char joined[512] = "";
                        while (i < argv->c.count) {
                            json_t *nv = argv->c.items[i];
                            const char *nt = (nv && nv->type == JSON_STRING) ? nv->str_val : "";
                            if (nt[0] == '-') break;
                            int is_sub = 0;
                            for (int s = 0; s < 8; s++) if (!strcmp(nt, subs[s])) is_sub = 1;
                            if (is_sub) break;
                            if (*joined) strncat(joined, " ", sizeof(joined) - strlen(joined) - 1);
                            strncat(joined, nt, sizeof(joined) - strlen(joined) - 1);
                            i++;
                        }
                        if (*joined) { strncat(pack, "|", sizeof(pack) - strlen(pack) - 1); strncat(pack, joined, sizeof(pack) - strlen(pack) - 1); }
                    } else {
                        strncat(pack, tok, sizeof(pack) - strlen(pack) - 1);
                        i++;
                    }
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coalesce_session_name_args");
    }
    return 0;
}
