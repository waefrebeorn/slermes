/* gate: real__gateway_hosted_room_links_py___short_string
 *
 * Was a GAP SENTINEL: it returned the literal "_short_string" for every input, so the gate read as a gap
 * whatever src/ held. The port is short_string (src/gateway/hosted_room_links.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * short_string(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_short_string");
        char *r = short_string(argv[i]);
        WCUP_VALSTR(r ? r : "!invalid");  /* NULL = the reference raises HostedRoomPeerError */
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_short_string");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
