/* gate: real__agent_portal_tags_py__conversation_tag
 *
 * Was a GAP SENTINEL: it returned the literal "conversation_tag" for every input, so the gate read as a gap
 * whatever src/ held. The port is hermes_conversation_tag (src/agent/portal_tags.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * hermes_conversation_tag(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("conversation_tag");
        char *r = hermes_conversation_tag(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("conversation_tag");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
