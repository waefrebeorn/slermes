/* gate: port__agent_auxiliary_client_py___coerce_positive_timeout
 *
 * WIRED TO THE PORT. The harness used to return the literal "_coerce_positive_timeout" for
 * every input, so the gate was PORT BLIND while src/agent/auxiliary_client_gaps.c already had
 * coerce_positive_timeout(). Python answers float for a positive number and None otherwise, so
 * the C side prints "%.1f" for a positive result and the empty string for None.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern double coerce_positive_timeout(double timeout);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _coerce_positive_timeout <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char buf[64];
        char *end = NULL;
        double d = strtod(argv[i], &end);
        WCUP_BEGIN("_coerce_positive_timeout");
        if (!end || end == argv[i] || *end != 0) {
            buf[0] = 0;                       /* not a number: Python returns None */
        } else {
            double r = coerce_positive_timeout(d);
            if (r > 0) snprintf(buf, sizeof buf, "%g", r);
            else buf[0] = 0;
        }
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_positive_timeout");
    }
    return 0;
}
