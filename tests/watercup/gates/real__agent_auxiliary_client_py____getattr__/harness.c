/* gate: __getattr__ */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_probe_stub_getattr_core(const char *name);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__getattr__");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_probe_stub_getattr_core((json_obj_get(fx, "attr") && json_obj_get(fx, "attr")->type == JSON_STRING ? json_obj_get(fx, "attr")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("__getattr__");
    }
    return 0;
}
