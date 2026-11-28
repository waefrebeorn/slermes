/* gate: port__hermes_cli_journey_py___clamp -- port of hermes_cli/journey.py::_clamp(v, lo, hi)
 *
 * The previous harness was a traced copy of pty_win_clamp(int, int) -- a DIFFERENT function from a
 * different module that happens to share the Python name. It called the wrong C symbol with the wrong
 * arity and printed an int cup, so all five fixtures "mismatched" while the real journey clamp was
 * never tested at all.
 *
 * Argument convention matches the runner: argument k of the call is in[(idx + k) % n]. With five
 * fixtures that yields lo/hi pairs in both orders (lo > hi happens), which exercises the branch
 * structure rather than only the interior case.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern double w_journey_clamp(double v, double lo, double hi);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s w_journey_clamp <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        WCUP_BEGIN("w_journey_clamp");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    double result = w_journey_clamp(strtod(argv[i], NULL),
                                    strtod(argv[2 + (idx + 1) % n], NULL),
                                    strtod(argv[2 + (idx + 2) % n], NULL));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    char buf[64];
    /* wc_run.py canonicalises Python floats with "%.17g", so match it exactly */
    snprintf(buf, sizeof(buf), "%.17g", result);
    WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("w_journey_clamp");
    }
    return 0;
}
