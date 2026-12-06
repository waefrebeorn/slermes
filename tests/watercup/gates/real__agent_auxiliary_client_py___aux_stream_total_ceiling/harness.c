/* gate: _aux_stream_total_ceiling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double aux__aux_stream_total_ceiling(double effective_timeout);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_stream_total_ceiling");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "t") : NULL;
        double r = aux__aux_stream_total_ceiling(tv && tv->type == JSON_NUMBER ? tv->num_val : 0.0);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_stream_total_ceiling");
    }
    return 0;
}
