/* gate: _telegramize_command_mentions */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_telegramize_core(const char *text, const char *platform_value, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_telegramize_command_mentions");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tg[8192];
        gw_telegramize_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), tg, sizeof(tg));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", tg);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_telegramize_command_mentions");
    }
    return 0;
}
