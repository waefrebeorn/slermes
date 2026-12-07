/* gate: _print_gateway_process_mismatch */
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
        WCUP_BEGIN("_print_gateway_process_mismatch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            if ((json_obj_get(fx, "has_mismatch") && json_obj_get(fx, "has_mismatch")->type == JSON_BOOL && json_obj_get(fx, "has_mismatch")->bool_val ? 1 : 0)) {
                json_t *pids = json_obj_get(fx, "pids");
                char joined[512] = "";
                if (pids && pids->type == JSON_ARRAY)
                    for (size_t i = 0; i < pids->c.count; i++) {
                        json_t *iv = pids->c.items[i];
                        if (!iv || iv->type != JSON_NUMBER || iv->num_val <= 0) continue;
                        if (*joined) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
                        char seg[32];
                        snprintf(seg, sizeof(seg), "%lld", (long long)iv->num_val);
                        strncat(joined, seg, sizeof(joined) - strlen(joined) - 1);
                    }
                strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                if ((json_obj_get(fx, "launchd_unsupported") && json_obj_get(fx, "launchd_unsupported")->type == JSON_BOOL && json_obj_get(fx, "launchd_unsupported")->bool_val ? 1 : 0)) {
                    strncat(pack, "\xe2\x9a\xa0 Gateway is running as a detached fallback process \xe2\x80\x94 launchd cannot supervise it", sizeof(pack) - strlen(pack) - 1);
                    char line2[1024];
                    snprintf(line2, sizeof(line2), "|  PID(s): %s", joined);
                    strncat(pack, line2, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "|  Auto-start at login and auto-restart on crash are NOT available.", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "|  Stop it with: slermes gateway stop", sizeof(pack) - strlen(pack) - 1);
                } else {
                    strncat(pack, "\xe2\x9a\xa0 Gateway process is running for this profile, but the service is not active", sizeof(pack) - strlen(pack) - 1);
                    char line2[1024];
                    snprintf(line2, sizeof(line2), "|  PID(s): %s", joined);
                    strncat(pack, line2, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "|  This is usually a manual foreground/tmux/nohup run, so `hermes gateway`", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "|  can refuse to start another copy until this process stops.", sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_print_gateway_process_mismatch");
    }
    return 0;
}
