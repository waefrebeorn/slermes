/* gate: _stale_thinking_on_wire */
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
        WCUP_BEGIN("_stale_thinking_on_wire");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int result = (json_obj_get(fx, "result") && json_obj_get(fx, "result")->type == JSON_BOOL && json_obj_get(fx, "result")->bool_val) ? 1 : 0;
            json_t *route = json_obj_get(fx, "route");
            char joined[256] = "";
            if (route && route->type == JSON_ARRAY)
                for (size_t i = 0; i < route->c.count; i++) {
                    json_t *rv = route->c.items[i];
                    if (i) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    if (rv && rv->type == JSON_STRING) strncat(joined, rv->str_val, sizeof(joined) - strlen(joined) - 1);
                }
            snprintf(pack, sizeof(pack), "%d|%s", result, joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stale_thinking_on_wire");
    }
    return 0;
}
