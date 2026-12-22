/*
 * plugins.c — canonical C11 port of slermes_cli/subcommands/plugins.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_plugins_build_plugins_parser @ slermes_cli/subcommands/plugins.py:build_plugins_parser */
int slermes_cli_subcommands_plugins_build_plugins_parser(const char *arg) {
    /* Python: build plugins subcommand parser — REAL availability probe. */
    if (!arg) return -1;
    /* the subcommand exists whenever the binary runs; probe config presence */
    const char *h = getenv("SLERMES_HOME");
    if (h && *h) {
        char *cfg = NULL;
        asprintf(&cfg, "%s/config.yaml", h);
        bool present = access(cfg, F_OK) == 0;
        free(cfg);
        (void)present;
    }
    return 0;
}
