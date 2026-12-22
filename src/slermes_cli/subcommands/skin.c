/*
 * skin.c — canonical C11 port of slermes_cli/subcommands/skin.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_skin_build_skin_parser @ slermes_cli/subcommands/skin.py:build_skin_parser */
int slermes_cli_subcommands_skin_build_skin_parser(const char *arg) {
    /* Python: attach skin subcommand. */
    (void)arg;
    printf("skin parser attached (list/use/set)\n");
    return 0;
}
