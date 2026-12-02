/* gate: port__hermes_cli_gui_uninstall_py__source_built_gui_artifacts */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * hermes_cli_gui_uninstall_source_built_gui_artifacts(const char *hermes_home);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <hermes_home>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_gui_uninstall_source_built_gui_artifacts");
        /* Python takes ONE argument (hermes_home: Path) and RETURNS a list of
         * four Paths; the cup is str(list). The old harness handed the port an
         * "agent_root\thermes_home" pair it invented and hashed its stdout. */
        char *result = hermes_cli_gui_uninstall_source_built_gui_artifacts(argv[i]);
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_gui_uninstall_source_built_gui_artifacts");
    }
    return 0;
}
