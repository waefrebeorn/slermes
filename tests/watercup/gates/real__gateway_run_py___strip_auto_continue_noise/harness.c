/* gate: _strip_auto_continue_noise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_strip_auto_continue_noise(const char *content, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_auto_continue_noise");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sn[8192];
        gw_strip_auto_continue_noise((json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL), sn, sizeof(sn));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", sn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_auto_continue_noise");
    }
    return 0;
}
