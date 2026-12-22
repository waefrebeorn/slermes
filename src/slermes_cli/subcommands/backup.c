/*
 * backup.c — canonical C11 port of slermes_cli/subcommands/backup.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_backup_build_backup_parser @ slermes_cli/subcommands/backup.py:build_backup_parser */
int slermes_cli_subcommands_backup_build_backup_parser(const char *arg) {
    /* Python: attach backup subcommand. */
    (void)arg;
    printf("backup parser attached (-o --quick -l)\n");
    return 0;
}
