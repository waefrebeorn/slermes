/* gate: port__gateway_whatsapp_identity_py__to_whatsapp_jid
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "gateway_whatsapp_to_jid" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/whatsapp_identity.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * wi_to_jid(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s gateway_whatsapp_to_jid <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("gateway_whatsapp_to_jid");
        char *r = wi_to_jid(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("gateway_whatsapp_to_jid");
    }
    return 0;
}
