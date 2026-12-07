/* gate: _prepare_profile_gateway_update_restart */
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
        WCUP_BEGIN("_prepare_profile_gateway_update_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *argv = json_obj_get(fx, "argv");
            int has_ext = 0;
            if (argv && argv->type == JSON_ARRAY)
                for (size_t i = 0; i < argv->c.count; i++) {
                    json_t *av = argv->c.items[i];
                    if (av && av->type == JSON_STRING && strcmp(av->str_val, "--external-supervisor") == 0) has_ext = 1;
                }
            int has_argv = argv && argv->type == JSON_ARRAY && argv->c.count > 0;
            if (has_argv && has_ext) snprintf(pack, sizeof(pack), "external-supervisor");
            else if ((json_obj_get(fx, "detached_ok") && json_obj_get(fx, "detached_ok")->type == JSON_BOOL && json_obj_get(fx, "detached_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "detached");
            else if (has_argv && (json_obj_get(fx, "cmdline_ok") && json_obj_get(fx, "cmdline_ok")->type == JSON_BOOL && json_obj_get(fx, "cmdline_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "detached-cmdline");
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prepare_profile_gateway_update_restart");
    }
    return 0;
}
