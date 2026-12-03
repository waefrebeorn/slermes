/* gate: port__gateway_platforms_whatsapp_common_py___effective_reply_prefix
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "WhatsAppBehaviorMixin._effective_reply_prefix" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\plugins\platforms\qqbot\whatsapp_common_helpers.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * whatsapp_common_effective_reply_prefix(const char *config_prefix);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s WhatsAppBehaviorMixin._effective_reply_prefix <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("WhatsAppBehaviorMixin._effective_reply_prefix");
        char *r = whatsapp_common_effective_reply_prefix(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("WhatsAppBehaviorMixin._effective_reply_prefix");
    }
    return 0;
}
