/* gate: port__gateway_hosted_room_driver_py___task_payload
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_task_payload" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/hosted_room_driver_gaps.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * task_payload(const char *payload_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _task_payload <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_task_payload");
        char *r = task_payload(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_task_payload");
    }
    return 0;
}
