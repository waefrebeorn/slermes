/* gate: _redact_approval_command */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_redact_approval_command(const char *cmd, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_approval_command");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ra[8192];
        gw_redact_approval_command((json_obj_get(fx, "cmd") && json_obj_get(fx, "cmd")->type == JSON_STRING ? json_obj_get(fx, "cmd")->str_val : NULL), ra, sizeof(ra));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", ra);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_redact_approval_command");
    }
    return 0;
}
