/* gate: _minted_here */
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
        WCUP_BEGIN("_minted_here");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *pid = (json_obj_get(fx, "prompt_id") && json_obj_get(fx, "prompt_id")->type == JSON_STRING ? json_obj_get(fx, "prompt_id")->str_val : NULL);
            const char *nonce = (json_obj_get(fx, "nonce") && json_obj_get(fx, "nonce")->type == JSON_STRING ? json_obj_get(fx, "nonce")->str_val : NULL);
            const char *dot = pid ? strchr(pid, '.') : NULL;
            int out;
            if (!dot) out = 1;
            else {
                size_t hl = (size_t)(dot - pid);
                out = nonce && strlen(nonce) == hl && strncmp(pid, nonce, hl) == 0;
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_minted_here");
    }
    return 0;
}
