/* gate: _peek_pool_entry */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern json_t *auxc_peek_pool_entry_core(const json_t *current_entry, const json_t *peek_entry, const json_t *peek_model_entry, int has_model, int peek_model_raises_typeerror);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_peek_pool_entry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *rr = auxc_peek_pool_entry_core(json_obj_get(fx, "current"), json_obj_get(fx, "peek"), json_obj_get(fx, "peek_model"), (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING && json_obj_get(fx, "model")->str_val && *json_obj_get(fx, "model")->str_val) ? 1 : 0, 0);
        char *dump = rr ? json_dumps_default(rr) : NULL;
        char pack[8192];
        /* entry identity packed as id field */
        const char *idv = "none";
        if (rr && rr->type == JSON_OBJECT) { json_t *iv = json_obj_get(rr, "id"); if (iv && iv->type == JSON_STRING) idv = iv->str_val; }
        snprintf(pack, sizeof(pack), "%s", idv ? idv : "none");
        free(dump);
        if (rr) json_free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_peek_pool_entry");
    }
    return 0;
}
