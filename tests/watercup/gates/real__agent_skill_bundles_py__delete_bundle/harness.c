/* gate: real__agent_skill_bundles_py__delete_bundle
 *
 * Was a GAP SENTINEL: it returned the literal "delete_bundle" for every input, so the gate read as a gap
 * whatever src/ held. The port is sbd_delete_bundle (src/agent/skill_bundles_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * sbd_delete_bundle(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("delete_bundle");
        char *r = sbd_delete_bundle(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("delete_bundle");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
