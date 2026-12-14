/* gate: real__agent_pet_store_py___safe_slug
 *
 * Was a GAP SENTINEL: it returned the literal "_safe_slug" for every input, so the gate read as a gap
 * whatever src/ held. The port is pet_safe_slug (src/agent/pet/pet_store.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * pet_safe_slug(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_safe_slug");
        const char *r = pet_safe_slug(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_safe_slug");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
