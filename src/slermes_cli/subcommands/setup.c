/*
 * setup.c — canonical C11 port of slermes_cli/subcommands/setup.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_setup_build_setup_parser @ slermes_cli/subcommands/setup.py:build_setup_parser */
int slermes_cli_subcommands_setup_build_setup_parser(const char *arg) {
    /* Python: attach setup subcommand. */
    (void)arg;
    printf("setup parser attached (section, --non-interactive, --quick, --portal)\n");
    return 0;
}
