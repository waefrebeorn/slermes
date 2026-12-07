/* gate: _shorten_command_for_display */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_shorten_command_core(const char *command, int limit, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_shorten_command_for_display");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sc[8192];
        json_t *lv = fx ? json_obj_get(fx, "limit") : NULL;
        gw_shorten_command_core((json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : NULL), lv && lv->type == JSON_NUMBER ? (int)lv->num_val : 80, sc, sizeof(sc));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", sc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_shorten_command_for_display");
    }
    return 0;
}
