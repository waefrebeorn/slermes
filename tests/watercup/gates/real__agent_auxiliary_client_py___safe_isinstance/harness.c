/* gate: _safe_isinstance */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_safe_isinstance_core_hint(const json_t *obj, const char *spec, int obj_is_float);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_safe_isinstance");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ov2 = fx ? json_obj_get(fx, "obj") : NULL;
        /* obj may be absent key vs explicit null: pass a sentinel via spec presence */
        int obj_is_float = 0;
        {
            const char *tok = strstr(argv[i], "\"obj\":");
            if (tok) {
                tok += 6;
                while (*tok && isspace((unsigned char)*tok)) tok++;
                if (*tok == '-' || isdigit((unsigned char)*tok)) {
                    for (const char *q = tok; *q && *q != ',' && *q != '}'; q++)
                        if (*q == '.' || *q == 'e' || *q == 'E') obj_is_float = 1;
                }
            }
        }
        int r = auxc_safe_isinstance_core_hint(ov2, (json_obj_get(fx, "spec") && json_obj_get(fx, "spec")->type == JSON_STRING ? json_obj_get(fx, "spec")->str_val : NULL), obj_is_float);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_safe_isinstance");
    }
    return 0;
}
