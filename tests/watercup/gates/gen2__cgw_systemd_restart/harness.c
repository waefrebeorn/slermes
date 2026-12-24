/* generated (gen2): cgw_systemd_restart — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern int cgw_systemd_restart(const char *a0);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cgw_systemd_restart");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("cgw_systemd_restart"); continue; }
        const json_t *e0 = json_array_get(arr, 0);
        const char *a0 = (e0 && e0->str_val) ? e0->str_val : "";
        long r = (long)cgw_systemd_restart(a0);
        WCUP_VALINT(r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("cgw_systemd_restart");
    }
    return 0;
}
