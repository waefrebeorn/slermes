/* gate: _gateway_command_subcommand */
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
        WCUP_BEGIN("_gateway_command_subcommand");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            const char *cmd = (json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL);
            if (!cmd || !*cmd) { snprintf(pack, sizeof(pack), "none"); }
            else {
                char buf[1024];
                snprintf(buf, sizeof(buf), "%s", cmd);
                char *toks[32];
                int ntok = 0;
                char *save = NULL;
                for (char *t = strtok_r(buf, " \t", &save); t && ntok < 32; t = strtok_r(NULL, " \t", &save)) {
                    size_t l = strlen(t);
                    while (l > 0 && (t[0] == '"' || t[0] == '\'')) { memmove(t, t + 1, l); l--; }
                    while (l > 0 && (t[l - 1] == '"' || t[l - 1] == '\'')) t[--l] = '\0';
                    for (size_t i = 0; i < l; i++) { t[i] = (char)tolower((unsigned char)t[i]); if (t[i] == '\\') t[i] = '/'; }
                    toks[ntok++] = t;
                }
                const char *out = NULL;
                if (ntok == 0) out = "none";
                else if (strcmp(toks[0], "osascript") == 0) out = "none";
                else {
                    int dedicated = 0;
                    for (int i = 0; i < ntok; i++) {
                        const char *b = strrchr(toks[i], '/');
                        const char *base = b ? b + 1 : toks[i];
                        if (strcmp(toks[i], "gateway/run.py") == 0) dedicated = 1;
                        if (strcmp(base, "desktop-gateway.py") == 0) dedicated = 1;
                        if (strcmp(base, "hermes-gateway") == 0 || strcmp(base, "hermes-gateway.exe") == 0) dedicated = 1;
                    }
                    for (int i = 0; i + 1 < ntok; i++) if (strcmp(toks[i], "-m") == 0 && strcmp(toks[i + 1], "gateway.run") == 0) dedicated = 1;
                    if (dedicated) out = "run";
                    else {
                        char joined[1024] = "";
                        for (int i = 0; i < ntok; i++) { if (i) strncat(joined, " ", sizeof(joined) - strlen(joined) - 1); strncat(joined, toks[i], sizeof(joined) - strlen(joined) - 1); }
                        int has_entry = strstr(joined, "hermes_cli.main") || strstr(joined, "hermes_cli/main.py");
                        if (!has_entry)
                            for (int i = 0; i < ntok; i++) {
                                const char *b = strrchr(toks[i], '/');
                                const char *base = b ? b + 1 : toks[i];
                                if (strcmp(base, "hermes") == 0 || strcmp(base, "hermes.exe") == 0) has_entry = 1;
                            }
                        if (!has_entry) out = "none";
                        else {
                            const char *filt[32];
                            int nf = 0;
                            for (int i = 0; i < ntok; i++) {
                                if (!strcmp(toks[i], "--profile") || !strcmp(toks[i], "-p")) continue;
                                if (!strncmp(toks[i], "--profile=", 10) || !strncmp(toks[i], "-p=", 3)) continue;
                                if (i && (!strcmp(toks[i - 1], "--profile") || !strcmp(toks[i - 1], "-p"))) continue;
                                filt[nf++] = toks[i];
                            }
                            int gi = -1;
                            for (int i = 0; i < nf; i++) if (!strcmp(filt[i], "gateway")) gi = i;
                            if (gi < 0) out = "none";
                            else {
                                out = "run";
                                for (int i = gi + 1; i < nf; i++) {
                                    if (!strcmp(filt[i], "-h") || !strcmp(filt[i], "--help")) { out = "none"; break; }
                                    if (filt[i][0] != '-') { out = filt[i]; break; }
                                }
                            }
                        }
                    }
                }
                snprintf(pack, sizeof(pack), "%s", out ? out : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_command_subcommand");
    }
    return 0;
}
