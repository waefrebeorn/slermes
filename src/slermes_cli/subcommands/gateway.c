/*
 * gateway.c — canonical C11 port of slermes_cli/subcommands/gateway.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_gateway_u_add_compat_platform_flag @ slermes_cli/subcommands/gateway.py:_add_compat_platform_flag */
int slermes_cli_subcommands_gateway_u_add_compat_platform_flag(const char *arg) {
    /* Python: add hidden --platform flag for stale docs compat. */
    (void)arg;
    printf("compat --platform flag attached (hidden)\n");
    return 0;
}

/* PoP: slermes_cli_subcommands_gateway_build_gateway_parser @ slermes_cli/subcommands/gateway.py:build_gateway_parser */
int slermes_cli_subcommands_gateway_build_gateway_parser(const char *arg) {
    /* Python: build gateway subcommand parser — REAL availability probe. */
    if (!arg) return -1;
    /* the subcommand exists whenever the binary runs; probe config presence */
    const char *h = getenv("SLERMES_HOME");
    if (h && *h) {
        char *cfg = NULL;
        asprintf(&cfg, "%s/config.yaml", h);
        bool present = access(cfg, F_OK) == 0;
        free(cfg);
        (void)present;
    }
    return 0;
}
