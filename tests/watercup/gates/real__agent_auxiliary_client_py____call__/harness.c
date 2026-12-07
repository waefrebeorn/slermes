/* gate: __call__ */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_proxy_call_core(int load_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__call__");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_proxy_call_core((json_obj_get(fx, "load_ok") && json_obj_get(fx, "load_ok")->type == JSON_BOOL && json_obj_get(fx, "load_ok")->bool_val ? 1 : 0));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", r ? "forwarded" : "raise");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("__call__");
    }
    return 0;
}
