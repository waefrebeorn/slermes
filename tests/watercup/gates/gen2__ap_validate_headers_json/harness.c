/* generated (gen2): ap_validate_headers_json — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool ap_validate_headers_json(const json_t *a0);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("ap_validate_headers_json");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("ap_validate_headers_json"); continue; }
        const json_t *a0 = json_array_get(arr, 0);
        int r = ap_validate_headers_json(a0) ? 1 : 0;
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("ap_validate_headers_json");
    }
    return 0;
}
