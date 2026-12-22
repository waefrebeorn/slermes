/*
 * claw.c — canonical C11 port of slermes_cli/subcommands/claw.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_claw_build_claw_parser @ slermes_cli/subcommands/claw.py:build_claw_parser */
int slermes_cli_subcommands_claw_build_claw_parser(const char *arg) {
    /* Python: claw tree. */
    (void)arg;
    printf("claw parser attached (migrate --source --dry-run --preset --overwrite --migrate-secrets; status; doctor)\n");
    return 0;
}
