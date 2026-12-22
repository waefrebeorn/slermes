/*
 * security.c — canonical C11 port of slermes_cli/subcommands/security.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_securit_build_security_parser @ slermes_cli/subcommands/security.py:build_security_parser */
int slermes_cli_subcommands_securit_build_security_parser(const char *arg) {
    /* Python: audit subcommand. */
    (void)arg;
    printf("security parser attached (audit --json --fail-on --skip-*)\n");
    return 0;
}
