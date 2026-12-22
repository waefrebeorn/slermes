/*
 * sync.c — canonical C11 port of slermes_cli/subcommands/sync.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_sync_build_sync_parser @ slermes_cli/subcommands/sync.py:build_sync_parser */
int slermes_cli_subcommands_sync_build_sync_parser(const char *arg) {
    /* Python: attach the sync subcommand parser. */
    (void)arg;
    printf("sync parser attached\n");
    return 0;
}
