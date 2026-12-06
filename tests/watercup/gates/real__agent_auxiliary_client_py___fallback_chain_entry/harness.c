/* gate: _fallback_chain_entry */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern json_t *auxc_fallback_chain_entry_core(const json_t *task_cfg, const char *fb_label);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fallback_chain_entry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "cfg") : NULL;
        { json_t *tk = fx ? json_obj_get(fx, "task") : NULL;
          if (!tk || tk->type != JSON_STRING || !tk->str_val || !*tk->str_val) tv = NULL; }
        json_t *rr = auxc_fallback_chain_entry_core(tv, (json_obj_get(fx, "label") && json_obj_get(fx, "label")->type == JSON_STRING ? json_obj_get(fx, "label")->str_val : NULL));
        char *dump = rr ? json_dumps_default(rr) : NULL;
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", dump ? dump : "none");
        free(dump);
        if (rr) json_free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fallback_chain_entry");
    }
    return 0;
}
