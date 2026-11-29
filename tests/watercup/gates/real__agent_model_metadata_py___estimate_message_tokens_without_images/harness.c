/* gate: real__agent_model_metadata_py___estimate_message_tokens_without_images — REAL port.
 *
 * Both gates over this function were fake for different reasons: this one was a GAP sentinel returning the
 * function name, and its sibling still points at a TAB-ECHO STUB that parsed a "msg\tstate\ttokens" argument
 * and printed the third field -- reading its own answer out of the input. The symbol is now a real port
 * (JSON message in, token count out), so this harness cups the RETURN over real message fixtures.
 *
 * The port prints its result for backwards compatibility, so stdout is redirected around the call; otherwise
 * those lines would be read as extra cups.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "watercup.h"

extern int agent_model_metadata_u_estimate_message_tokens_without_images(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s fn <message-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("estimate_message_tokens_without_images");
        fflush(stdout);
        int sv = dup(1);
        FILE *dn = fopen("/dev/null", "w");
        if (dn) dup2(fileno(dn), 1);
        int n = agent_model_metadata_u_estimate_message_tokens_without_images(argv[i]);
        fflush(stdout);
        if (dn) { dup2(sv, 1); fclose(dn); close(sv); }
        char b[32];
        snprintf(b, sizeof b, "%d", n);
        WCUP_VALSTR(b);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("estimate_message_tokens_without_images");
    }
    return 0;
}
