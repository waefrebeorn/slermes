/* gate: scoped_runtime_main */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern json_t *aux__scoped_runtime_main(const json_t *main_runtime);
extern void aux__reset_runtime_main(json_t *token);
extern char *aux__runtime_main_value(const char *field);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("scoped_runtime_main");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tok = aux__scoped_runtime_main(json_obj_get(fx, "runtime"));
        char *rr = aux__runtime_main_value("provider");
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        aux__reset_runtime_main(tok);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("scoped_runtime_main");
    }
    return 0;
}
