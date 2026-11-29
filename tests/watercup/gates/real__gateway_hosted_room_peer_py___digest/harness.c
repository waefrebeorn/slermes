/* gate: real__gateway_hosted_room_peer_py___digest -- new port (src/gateway/hosted_room_grant.c).
 * Python returns the value when it matches ^[0-9a-f]{64}$ and raises otherwise, so the C side prints the value or
 * ERR, and the twin maps the raise to ERR to compare like with like.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int hrp_is_digest(const char *value);

static void trace_one(const char *input) {
    WCUP_BEGIN("_digest");
    if (hrp_is_digest(input)) WCUP_VALSTR(input);
    else WCUP_VALSTR("ERR");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_digest");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _digest <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
