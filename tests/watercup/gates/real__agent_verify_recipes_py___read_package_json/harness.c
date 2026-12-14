/* gate: real__agent_verify_recipes_py___read_package_json
 *
 * Was a GAP SENTINEL: it returned the literal "_read_package_json" for every input, so the gate read as a gap
 * whatever src/ held. The port is recipe_read_package_json (src/agent/verify/verify_recipes.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * recipe_read_package_json(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_package_json");
        char *r = recipe_read_package_json(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_package_json");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
