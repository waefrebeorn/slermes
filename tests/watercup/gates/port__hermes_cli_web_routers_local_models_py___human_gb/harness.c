/* gate: {'name': 'port__hermes_cli_web_routers_local_models_py___human_gb', 'subsystem': 'auto', 'kind': 'cup', 'c_src': 'harness.c', 'c_fn': '_human_gb', 'py_module': 'hermes_cli/web_routers/local_models.py', 'py_fn': '_human_gb', 'inputs': [0, 1, 42, 1024, -7], 'extra_src': ['lib/libjson/json.c', 'src/agent/logger.c', 'src/cli/paths.c', 'src/hermes_cli/fs_replace.c', 'src/hermes_cli/web_routers/local_models_gaps.c'], 'cflags': ['-I', 'include', '-I', 'lib', '-I', 'lib/libjson', '-I', 'src', '-DHERMES_VERSION="0.21.0"', '-DHERMES_RELEASE_DATE="2026-10-15"', '-DATADIR="/usr/share/hermes"'], 'classification': 'PORTED'} — GAP sentinel for _human_gb */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

/* WIRED TO THE PORT. This file used to be a GAP SENTINEL: it returned the literal string
 * "_human_gb" without calling anything, so the gate reported PORT BLIND on every input
 * whatever the port did. The port exists (src/hermes_cli/web_routers/port_local_models.c,
 * lm_human_gb: double -> "%.1f GB" of n/2^30) and was simply never called. */
extern char *lm_human_gb(double n);   /* caller frees */

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _human_gb <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_human_gb");
        char *r = lm_human_gb(strtod(argv[i], NULL));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_human_gb");
    }
    return 0;
}
