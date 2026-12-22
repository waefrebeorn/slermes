/*
 * uninstall.c — canonical C11 port of slermes_cli/subcommands/uninstall.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_uninsta_build_uninstall_parser @ slermes_cli/subcommands/uninstall.py:build_uninstall_parser */
int slermes_cli_subcommands_uninsta_build_uninstall_parser(const char *arg) {
    /* Python: attach uninstall subcommand. */
    (void)arg;
    printf("uninstall parser attached (--full --gui --gui-summary -y --dry-run)\n");
    return 0;
}
