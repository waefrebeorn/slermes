/* gate: port__gateway_platforms_base_py__format_tool_event
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "format_tool_event" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/platforms/platforms_base_helpers.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * gw_base__format_tool_event(int kind, const char *tool_name, const char *preview,
                                 const char *args_keys_json, int mode, int preview_max_len);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s format_tool_event <input>...\n", argv[0]); return 2; }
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
        WCUP_BEGIN("format_tool_event");
        char *r = gw_base__format_tool_event((int)strtol(argv[i], NULL, 10), row1, row2, row3, (int)strtol(row4, NULL, 10), (int)strtol(row5, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("format_tool_event");
    }
    return 0;
}
