/* gate: cmd_completion */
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
        WCUP_BEGIN("cmd_completion");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *shell = (json_obj_get(fx, "shell") && json_obj_get(fx, "shell")->type == JSON_STRING ? json_obj_get(fx, "shell")->str_val : NULL);
            char lang[64];
            snprintf(lang, sizeof(lang), "%s", shell ? shell : "bash");
            if (strcmp(lang, "zsh") && strcmp(lang, "fish")) snprintf(lang, sizeof(lang), "bash");
            snprintf(pack, sizeof(pack), "gen:%s", lang);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_completion");
    }
    return 0;
}
