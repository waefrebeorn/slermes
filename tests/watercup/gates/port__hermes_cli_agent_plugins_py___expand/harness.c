/* gate: port__hermes_cli_agent_plugins_py___expand — ap_expand, called with REAL arguments.
 *
 * The previous harness called ap_expand() with zero arguments (a stale template against a 5-parameter
 * function), so the gate was a permanent BUILD FAIL. The fixture now carries the three inputs the reference
 * takes, separated by '|':  <value>|<plugin_root>|<data_root>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern void ap_expand(const char *value, const char *plugin_root, const char *data_root,
                      char *out, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s ap_expand <value|root|data>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char fixture[4096];
        snprintf(fixture, sizeof fixture, "%s", argv[i]);
        char *parts[3] = { fixture, NULL, NULL };
        int np = 1;
        for (char *p = fixture; *p && np < 3; p++) {
            if (*p == '|') { *p = '\0'; parts[np++] = p + 1; }
        }
        if (np < 3) { fprintf(stderr, "fixture needs value|root|data: %s\n", argv[i]); return 3; }

        char out[8192];
        WCUP_BEGIN("ap_expand");
        ap_expand(parts[0], parts[1], parts[2], out, sizeof out);
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("ap_expand");
    }
    return 0;
}
