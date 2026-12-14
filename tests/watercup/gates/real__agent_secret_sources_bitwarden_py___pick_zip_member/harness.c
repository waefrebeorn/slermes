/* gate: real__agent_secret_sources_bitwarden_py___pick_zip_member
 *
 * Was a GAP SENTINEL: it returned the literal "_pick_zip_member" for every input, so the gate read as a gap
 * whatever src/ held. The port is bw_pick_zip_member (src/agent/secret_sources/bitwarden_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bw_pick_zip_member(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_pick_zip_member");
        char *r = bw_pick_zip_member(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_pick_zip_member");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
