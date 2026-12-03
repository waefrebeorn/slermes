/* gate: {'name': 'port__hermes_cli_container_boot_py___read_prior_exit_label', 'subsystem': 'auto', 'kind': 'cup', 'c_src': 'harness.c', 'c_fn': 'path', 'py_module': 'hermes_cli/container_boot.py', 'py_fn': '_read_prior_exit_label', 'inputs': ['/home/wubu/.hermes/profiles/null/cache/scratch/wcup_p0_34vleqga.txt', '/home/wubu/.hermes/profiles/null/cache/scratch/wcup_p1_yvrj4vkk.txt', '/home/wubu/.hermes/profiles/null/cache/scratch/wcup_p2_cc3_i_q0.txt', '/home/wubu/.hermes/profiles/null/cache/scratch/wcup_p3_462ec95v.txt', '/home/wubu/.hermes/profiles/null/cache/scratch/wcup_p4_lfcbvasq.txt'], 'extra_src': ['lib/libjson/json.c', 'src/agent/logger.c', 'src/cli/paths.c', 'src/hermes_cli/fs_replace.c', 'src/hermes_cli/container_boot.c', 'src/gateway/lifecycle_ledger.c'], 'cflags': ['-I', 'include', '-I', 'lib', '-I', 'lib/libjson', '-I', 'src'], 'classification': 'PORTED'} — GAP sentinel for _read_prior_exit_label */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

/* The port exists: llg_read_prior_exit_label(const char *) in src/gateway/lifecycle_ledger.c. This gate was a GAP sentinel that
 * echoed the function name, so it measured nothing. One string per case: the
 * argument is handed over untouched, exactly as the C caller receives it. */
char *llg_read_prior_exit_label(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("_read_prior_exit_label");
    char *out = llg_read_prior_exit_label(input);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_read_prior_exit_label");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _read_prior_exit_label <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
