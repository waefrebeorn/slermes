/* gate: port__agent_pet_store_py__slugify
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "slugify" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\agent\pet\pet_store.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * pet_slugify(const char *name);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s slugify <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("slugify");
        char *r = pet_slugify(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("slugify");
    }
    return 0;
}
