/* gate: port__hermes_cli_agent_plugins_py___resolve_scoped_path — real arguments, real verdict.
 *
 * The previous harness called ap_resolve_scoped_path() with zero arguments (stale template vs a 4-parameter
 * function) and cupped the literal string "void": a permanent BUILD FAIL that could never fail.
 * Fixture:  <value>|<plugin_root>|<data_root>
 * Cup:      "OK:<resolved>"  or  "ERR:<the reference's message>"
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern int ap_resolve_scoped_path(const char *value, const char *plugin_root, const char *data_root,
                                  char *out, size_t out_sz, char *err, size_t err_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s ap_resolve_scoped_path <value|root|data>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char fixture[4096];
        snprintf(fixture, sizeof fixture, "%s", argv[i]);
        char *parts[3] = { fixture, NULL, NULL };
        int np = 1;
        for (char *p = fixture; *p && np < 3; p++) {
            if (*p == '|') { *p = '\0'; parts[np++] = p + 1; }
        }
        if (np < 3) { fprintf(stderr, "fixture needs value|root|data: %s\n", argv[i]); return 3; }

        char out[4096], err[512], cupval[4608];
        WCUP_BEGIN("ap_resolve_scoped_path");
        int ok = ap_resolve_scoped_path(parts[0], parts[1], parts[2], out, sizeof out, err, sizeof err);
        snprintf(cupval, sizeof cupval, "%s%s", ok ? "OK:" : "ERR:", ok ? out : err);
        WCUP_VALSTR(cupval);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("ap_resolve_scoped_path");
    }
    return 0;
}
