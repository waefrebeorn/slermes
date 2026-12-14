/* gate: real__agent_verify_recipes_py__detect_package_manager
 *
 * Was a GAP SENTINEL: it returned the literal "detect_package_manager" for every input, so the gate read as a gap
 * whatever src/ held. The port is recipe_detect_package_manager (src/agent/verify/verify_recipes.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * recipe_detect_package_manager(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("detect_package_manager");
        char *r = recipe_detect_package_manager(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("detect_package_manager");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
