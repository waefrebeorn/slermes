/* gate: real__gateway_platforms_msgraph_webhook_py___normalize_resource_value
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_resource_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is msgraph_normalize_resource_value (src/gateway/platforms/msgraph_webhook_security.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * msgraph_normalize_resource_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_resource_value");
        char *r = msgraph_normalize_resource_value(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_resource_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
