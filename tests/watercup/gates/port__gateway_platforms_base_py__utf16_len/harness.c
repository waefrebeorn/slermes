/* gate: utf16_len */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern long long gw_utf16_len_core(const char *s);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("utf16_len");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", gw_utf16_len_core((json_obj_get(fx, "s") && json_obj_get(fx, "s")->type == JSON_STRING ? json_obj_get(fx, "s")->str_val : NULL)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("utf16_len");
    }
    return 0;
}
