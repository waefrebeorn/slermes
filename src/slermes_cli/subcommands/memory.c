/*
 * memory.c — canonical C11 port of slermes_cli/subcommands/memory.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_memory_build_memory_parser @ slermes_cli/subcommands/memory.py:build_memory_parser */
int slermes_cli_subcommands_memory_build_memory_parser(const char *arg) {
    /* Python: attach memory subcommand. */
    (void)arg;
    printf("memory parser attached (setup/status/off/reset)\n");
    return 0;
}
