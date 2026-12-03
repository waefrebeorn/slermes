/* gate: port__gateway_hosted_room_discussion_py___member_by_id
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_member_by_id" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/hosted_room_discussion.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * member_by_id(const char *room_json, const char *member_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _member_by_id <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("_member_by_id");
        char *r = member_by_id(a0, a1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_member_by_id");
    }
    return 0;
}
