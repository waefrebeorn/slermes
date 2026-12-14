/* gate: real__gateway_hosted_room_peer_py__decode_room_grant
 *
 * Was a GAP SENTINEL: it returned the literal "decode_room_grant" for every input, so the gate read as a gap
 * whatever src/ held. The port is decode_room_grant (src/gateway/hosted_room_peer_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * decode_room_grant(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("decode_room_grant");
        char *r = decode_room_grant(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("decode_room_grant");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
