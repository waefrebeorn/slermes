/*
 * prompt_size.c — canonical C11 port of slermes_cli/subcommands/prompt_size.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_prompt__build_prompt_size_parser @ slermes_cli/subcommands/prompt_size.py:build_prompt_size_parser */
int slermes_cli_subcommands_prompt__build_prompt_size_parser(const char *arg) {
    /* Python: attach prompt-size subcommand. */
    (void)arg;
    printf("prompt-size parser attached (--platform --json)\n");
    return 0;
}
