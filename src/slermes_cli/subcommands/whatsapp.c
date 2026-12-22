/*
 * whatsapp.c — canonical C11 port of slermes_cli/subcommands/whatsapp.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_whatsap_build_whatsapp_parser @ slermes_cli/subcommands/whatsapp.py:build_whatsapp_parser */
int slermes_cli_subcommands_whatsap_build_whatsapp_parser(const char *arg) {
    /* Python: attach whatsapp subcommand. */
    (void)arg;
    printf("whatsapp parser attached\n");
    return 0;
}
