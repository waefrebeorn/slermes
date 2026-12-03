/* gate: port__hermes_cli_web_routers_local_models_py___model_id_for
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_model_id_for" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/web_routers/local_models.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * model_id_for(const char *gguf);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _model_id_for <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_model_id_for");
        char *r = model_id_for(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_model_id_for");
    }
    return 0;
}
