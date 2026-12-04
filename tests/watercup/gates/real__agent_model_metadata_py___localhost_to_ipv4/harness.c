/* gate: real__agent_model_metadata_py___localhost_to_ipv4
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/port_model_metadata.c::mm_localhost_to_ipv4.
 *
 * Python: re.sub(r"^(https?://)localhost(?=[:/]|$)", r"\1" + "127.0.0.1", url, count=1).
 * Scheme-anchored and lowercase-only, so "HTTP://localhost" is NOT rewritten, the
 * boundary excludes "localhostfoo", and a "localhost" inside the query string is
 * untouched. Only the first occurrence can ever match anyway (it is anchored).
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *mm_localhost_to_ipv4(const char *url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _localhost_to_ipv4 <url>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_localhost_to_ipv4");
        char *r = mm_localhost_to_ipv4(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_localhost_to_ipv4");
    }
    return 0;
}
