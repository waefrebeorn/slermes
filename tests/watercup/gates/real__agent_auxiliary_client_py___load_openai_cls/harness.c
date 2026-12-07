/* gate: _load_openai_cls */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_load_openai_cls_core(int import_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_openai_cls");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *iv = fx ? json_obj_get(fx, "import_ok") : NULL;
        int r = auxc_load_openai_cls_core(iv && iv->type == JSON_BOOL && iv->bool_val ? 1 : 0);
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", r ? "OpenAI" : "raise");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_load_openai_cls");
    }
    return 0;
}
