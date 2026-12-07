/* gate: _first_positional_argv */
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
        WCUP_BEGIN("_first_positional_argv");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *args = json_obj_get(fx, "command_argv");
            if (args && args->type == JSON_ARRAY && args->c.count > 0 && args->c.items[0] && args->c.items[0]->type == JSON_STRING) snprintf(pack, sizeof(pack), "%s", args->c.items[0]->str_val);
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_first_positional_argv");
    }
    return 0;
}
