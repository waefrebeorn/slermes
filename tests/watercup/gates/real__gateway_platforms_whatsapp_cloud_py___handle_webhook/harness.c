/* gate: real__gateway_platforms_whatsapp_cloud_py___handle_webhook
 *
 * Was a GAP SENTINEL: it returned the literal "_handle_webhook" for every input, so the gate read as a gap
 * whatever src/ held. The port is wac_handle_webhook (src/plugins/platforms/whatsapp_cloud/whatsapp_cloud.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * wac_handle_webhook(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_handle_webhook");
        char *r = wac_handle_webhook(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_handle_webhook");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
