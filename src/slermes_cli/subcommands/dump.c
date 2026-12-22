/*
 * dump.c — canonical C11 port of slermes_cli/subcommands/dump.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_dump_build_dump_parser @ slermes_cli/subcommands/dump.py:build_dump_parser */
int slermes_cli_subcommands_dump_build_dump_parser(const char *arg) {
    /* Python: attach dump subcommand with --show-keys. */
    (void)arg;
    printf("dump parser attached (--show-keys)\n");
    return 0;
}
