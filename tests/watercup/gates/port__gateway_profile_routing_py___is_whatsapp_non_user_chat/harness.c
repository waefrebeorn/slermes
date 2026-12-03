/* gate: port__gateway_profile_routing_py___is_whatsapp_non_user_chat
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_is_whatsapp_non_user_chat" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/port_gateway_profile_routing.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int pr_is_whatsapp_non_user_chat(const char *chat_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _is_whatsapp_non_user_chat <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_is_whatsapp_non_user_chat");
        int r = (int)pr_is_whatsapp_non_user_chat(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_whatsapp_non_user_chat");
    }
    return 0;
}
