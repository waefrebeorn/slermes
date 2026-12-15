/* gate: _should_skip_same_provider_retry */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_should_skip_same_provider_retry_core(const char *task, const char *transport, const char *error_str);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_should_skip_same_provider_retry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ev = fx ? json_obj_get(fx, "verdict") : NULL;
        const char *transport = NULL;
        if (ev && ev->type == JSON_OBJECT) {
            /* fixtures carry the transport at verdict.transport (some at
             * verdict.error_context.transport); read the real path first. */
            json_t *tv = json_obj_get(ev, "transport");
            if (!tv) { json_t *ec = json_obj_get(ev, "error_context"); if (ec) tv = json_obj_get(ec, "transport"); }
            if (tv && tv->type == JSON_STRING) transport = tv->str_val;
        }
        int r = auxc_should_skip_same_provider_retry_core((json_obj_get(fx, "task") && json_obj_get(fx, "task")->type == JSON_STRING ? json_obj_get(fx, "task")->str_val : NULL), transport, (json_obj_get(fx, "error") && json_obj_get(fx, "error")->type == JSON_STRING ? json_obj_get(fx, "error")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_should_skip_same_provider_retry");
    }
    return 0;
}
