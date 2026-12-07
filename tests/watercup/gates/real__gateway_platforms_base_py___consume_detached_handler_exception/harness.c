/* gate: _consume_detached_handler_exception */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_detached_exc_core(int cancelled, int has_exc);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_consume_detached_handler_exception");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_detached_exc_core((json_obj_get(fx, "cancelled") && json_obj_get(fx, "cancelled")->type == JSON_BOOL && json_obj_get(fx, "cancelled")->bool_val ? 1 : 0), (json_obj_get(fx, "has_exc") && json_obj_get(fx, "has_exc")->type == JSON_BOOL && json_obj_get(fx, "has_exc")->bool_val ? 1 : 0));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_consume_detached_handler_exception");
    }
    return 0;
}
