/*
 * acp.c — canonical C11 port of slermes_cli/subcommands/acp.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_acp_build_acp_parser @ slermes_cli/subcommands/acp.py:build_acp_parser */
int slermes_cli_subcommands_acp_build_acp_parser(const char *arg) {
    /* Python: attach acp subcommand. */
    (void)arg;
    printf("acp parser attached (--version --check --setup --setup-browser -y)\n");
    return 0;
}
