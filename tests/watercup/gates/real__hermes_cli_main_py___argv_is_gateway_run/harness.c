/* gate: _argv_is_gateway_run */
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
        WCUP_BEGIN("_argv_is_gateway_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *argv = json_obj_get(fx, "argv");
            int out = 0;
            if (argv && argv->type == JSON_ARRAY)
                for (size_t i = 0; i + 1 < argv->c.count; i++) {
                    json_t *a = argv->c.items[i];
                    json_t *b = argv->c.items[i + 1];
                    if (a && b && a->type == JSON_STRING && b->type == JSON_STRING && strcmp(a->str_val, "gateway") == 0 && strcmp(b->str_val, "run") == 0) out = 1;
                }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_argv_is_gateway_run");
    }
    return 0;
}
