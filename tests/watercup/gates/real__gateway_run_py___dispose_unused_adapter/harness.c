/* gate: _dispose_unused_adapter */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_dispose_core(int adapter_none, int raises, int timed_out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_dispose_unused_adapter");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_dispose_core((json_obj_get(fx, "none") && json_obj_get(fx, "none")->type == JSON_BOOL && json_obj_get(fx, "none")->bool_val ? 1 : 0), (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0), (json_obj_get(fx, "timed_out") && json_obj_get(fx, "timed_out")->type == JSON_BOOL && json_obj_get(fx, "timed_out")->bool_val ? 1 : 0));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_dispose_unused_adapter");
    }
    return 0;
}
