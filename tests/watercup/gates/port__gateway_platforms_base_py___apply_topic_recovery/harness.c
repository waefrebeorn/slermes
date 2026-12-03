/* gate: port__gateway_platforms_base_py___apply_topic_recovery
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_apply_topic_recovery" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/platforms_base_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * gw_base__apply_topic_recovery(const char *thread_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _apply_topic_recovery <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_apply_topic_recovery");
        char *r = gw_base__apply_topic_recovery(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_topic_recovery");
    }
    return 0;
}
