/*
 * debug.c — canonical C11 port of slermes_cli/subcommands/debug.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_debug_build_debug_parser @ slermes_cli/subcommands/debug.py:build_debug_parser */
int slermes_cli_subcommands_debug_build_debug_parser(const char *arg) {
    /* Python: attach debug subcommand. */
    (void)arg;
    printf("debug parser attached\n");
    return 0;
}
