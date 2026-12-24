/* generated (gen2): console_engine_contains_shell_syntax — N-arg JSON-array fixture marshalling */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern int console_engine_contains_shell_syntax(const char *a0, const char *a1);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("console_engine_contains_shell_syntax");
        char *err = NULL;
        json_t *arr = json_parse(argv[i], &err);
        if (!arr || arr->type != JSON_ARRAY) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("console_engine_contains_shell_syntax"); continue; }
        const json_t *e0 = json_array_get(arr, 0);
        const char *a0 = (e0 && e0->str_val) ? e0->str_val : "";
        const json_t *e1 = json_array_get(arr, 1);
        const char *a1 = (e1 && e1->str_val) ? e1->str_val : "";
        long r = (long)console_engine_contains_shell_syntax(a0, a1);
        WCUP_VALINT(r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("console_engine_contains_shell_syntax");
    }
    return 0;
}
