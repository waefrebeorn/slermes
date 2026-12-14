/* gate: port__gateway_hosted_room_discussion_py___unaddressed_member_mentions
 *
 * Was a GAP SENTINEL: it returned the literal "_unaddressed_member_mentions" for every input, so the gate read as a gap
 * whatever src/ held. The port is unaddressed_member_mentions (src/gateway/hosted_room_discussion.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * unaddressed_member_mentions(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_unaddressed_member_mentions");
        char *r = unaddressed_member_mentions(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_unaddressed_member_mentions");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
