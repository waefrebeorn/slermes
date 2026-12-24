/* generated (gen2): config_coerce_config_version — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern int config_coerce_config_version(const char *a0);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("config_coerce_config_version");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("config_coerce_config_version"); continue; }
        const json_t *e0 = json_array_get(arr, 0);
        const char *a0 = (e0 && e0->str_val) ? e0->str_val : "";
        long r = (long)config_coerce_config_version(a0);
        WCUP_VALINT(r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("config_coerce_config_version");
    }
    return 0;
}
