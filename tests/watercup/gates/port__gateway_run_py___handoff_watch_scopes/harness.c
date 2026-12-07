/* gate: _handoff_watch_scopes */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_handoff_scopes_core(int multiplex, int resolver_raises, const json_t *homes);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_handoff_watch_scopes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_handoff_scopes_core((json_obj_get(fx, "multiplex") && json_obj_get(fx, "multiplex")->type == JSON_BOOL && json_obj_get(fx, "multiplex")->bool_val ? 1 : 0), (json_obj_get(fx, "resolver_raises") && json_obj_get(fx, "resolver_raises")->type == JSON_BOOL && json_obj_get(fx, "resolver_raises")->bool_val ? 1 : 0), json_obj_get(fx, "homes"));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handoff_watch_scopes");
    }
    return 0;
}
