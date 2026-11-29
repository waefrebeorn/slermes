/* gate: real__gateway_hosted_room_peer_py___b64decode -- new port (src/gateway/hosted_room_grant.c).
 *
 * Prints the decoded bytes as hex, or ERR when the input is invalid, matching Python's hex-of-bytes / raise.
 * The byte form matters: comparing decoded text would hide a wrong byte that happens to render the same.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern long hrp_b64decode(const char *value, unsigned char *out, size_t cap);

static void trace_one(const char *input) {
    WCUP_BEGIN("_b64decode");
    unsigned char buf[1024];
    long n = hrp_b64decode(input, buf, sizeof buf);
    if (n < 0) {
        WCUP_VALSTR("ERR");
    } else {
        char hex[2100];
        size_t o = 0;
        for (long i = 0; i < n; i++) o += (size_t)snprintf(hex + o, sizeof hex - o, "%02x", buf[i]);
        hex[o] = 0;
        WCUP_VALSTR(hex);
    }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_b64decode");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _b64decode <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
