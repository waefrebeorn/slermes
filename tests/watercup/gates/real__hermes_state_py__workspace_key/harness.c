/* gate: real__hermes_state_py__workspace_key
 *
 * The port (cs_workspace_key) already existed but was `static`, so no harness could reach it.
 * This calls the exported wrapper cs_workspace_key_json. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cs_workspace_key_json(const char *row_json);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("ws_workspace_key");
        char *r = cs_workspace_key_json(argv[i]);
        WCUP_VALSTR(r ? r : "null");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("ws_workspace_key");
    }
    return 0;
}
