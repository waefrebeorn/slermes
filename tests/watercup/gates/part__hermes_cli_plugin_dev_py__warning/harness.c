/* gate: part__hermes_cli_plugin_dev_py__warning
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "warning" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/file_safety.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * get_sandbox_mirror_warning(const char *path);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s warning <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("warning");
        char *r = get_sandbox_mirror_warning(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("warning");
    }
    return 0;
}
