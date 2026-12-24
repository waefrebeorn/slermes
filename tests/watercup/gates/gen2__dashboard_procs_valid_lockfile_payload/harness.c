/* generated (gen2): dashboard_procs_valid_lockfile_payload — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern int dashboard_procs_valid_lockfile_payload(const char *a0, const char *a1);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("dashboard_procs_valid_lockfile_payload");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("dashboard_procs_valid_lockfile_payload"); continue; }
        const json_t *e0 = json_array_get(arr, 0);
        const char *a0 = (e0 && e0->str_val) ? e0->str_val : "";
        const json_t *e1 = json_array_get(arr, 1);
        const char *a1 = (e1 && e1->str_val) ? e1->str_val : "";
        long r = (long)dashboard_procs_valid_lockfile_payload(a0, a1);
        WCUP_VALINT(r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("dashboard_procs_valid_lockfile_payload");
    }
    return 0;
}
