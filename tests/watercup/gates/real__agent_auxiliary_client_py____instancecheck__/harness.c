/* gate: __instancecheck__ */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_proxy_instancecheck_core(int obj_is_loaded_instance);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__instancecheck__");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_proxy_instancecheck_core((json_obj_get(fx, "is_instance") && json_obj_get(fx, "is_instance")->type == JSON_BOOL && json_obj_get(fx, "is_instance")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("__instancecheck__");
    }
    return 0;
}
