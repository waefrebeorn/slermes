/* gate: part__gateway_stream_consumer_py___strip_orphan_close_tags
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_strip_orphan_close_tags" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/think_scrubber.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int think_scrubber_strip_orphan_close_tags(const char *src, int len, char *dst, int dst_cap);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _strip_orphan_close_tags <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        const char *row3 = argv[2 + (idx + 3) % n];
        WCUP_BEGIN("_strip_orphan_close_tags");
        WCUP_VALINT(think_scrubber_strip_orphan_close_tags(argv[i], (int)strtol(row1, NULL, 10), row2, (int)strtol(row3, NULL, 10)));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_orphan_close_tags");
    }
    return 0;
}
