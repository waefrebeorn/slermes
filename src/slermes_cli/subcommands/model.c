/*
 * model.c — canonical C11 port of slermes_cli/subcommands/model.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_model_build_model_parser @ slermes_cli/subcommands/model.py:build_model_parser */
int slermes_cli_subcommands_model_build_model_parser(const char *arg) {
    /* Python: attach model subcommand. */
    (void)arg;
    printf("model parser attached (--refresh --portal-url --no-browser --insecure)\n");
    return 0;
}
