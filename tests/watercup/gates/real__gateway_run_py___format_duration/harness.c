/* gate: _format_duration */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_format_duration(double seconds, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_duration");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "seconds") : NULL;
        char dur[64];
        gw_format_duration(sv && sv->type == JSON_NUMBER ? sv->num_val : 0.0, dur, sizeof(dur));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", dur);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_duration");
    }
    return 0;
}
