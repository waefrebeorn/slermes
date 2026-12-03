/* gate: port__gateway_outbound_send_py___get_cron_auto_delivery_target
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_get_cron_auto_delivery_target" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/tools/send_message_tool.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int send_message_get_cron_auto_delivery_target(char *platform_out, size_t platform_size,
                                                char *chat_id_out, size_t chat_id_size,
                                                char *thread_id_out, size_t thread_id_size);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _get_cron_auto_delivery_target <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        const char *row3 = argv[2 + (idx + 3) % n];
        const char *row4 = argv[2 + (idx + 4) % n];
        const char *row5 = argv[2 + (idx + 5) % n];
        WCUP_BEGIN("_get_cron_auto_delivery_target");
        WCUP_VALINT(send_message_get_cron_auto_delivery_target(argv[i], (size_t)strtol(row1, NULL, 10), row2, (size_t)strtol(row3, NULL, 10), row4, (size_t)strtol(row5, NULL, 10)));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_cron_auto_delivery_target");
    }
    return 0;
}
