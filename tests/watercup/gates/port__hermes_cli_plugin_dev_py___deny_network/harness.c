/* gate: port__hermes_cli_plugin_dev_py___deny_network — traced copy of hermes_cli_plugin_dev_deny_network (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern int hermes_cli_plugin_dev_deny_network(void);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_plugin_dev_deny_network <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_plugin_dev_deny_network");
        /* Python raises RuntimeError on every call; the twin
         * trace renders that as ERROR:RuntimeError. Mirror it. */
        int denied = hermes_cli_plugin_dev_deny_network();
        WCUP_VALSTR(denied ? "ERROR:RuntimeError" : "ok");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_plugin_dev_deny_network");
    }
    return 0;
}
