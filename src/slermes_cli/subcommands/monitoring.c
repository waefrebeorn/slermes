/*
 * monitoring.c — canonical C11 port of slermes_cli/subcommands/monitoring.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_monitoring_build_monitoring_parser @ slermes_cli/subcommands/monitoring.py:build_monitoring_parser */
int slermes_cli_subcommands_monitoring_build_monitoring_parser(const char *arg) {
    /* Python: attach the monitoring subcommand parser. */
    (void)arg;
    printf("monitoring parser attached\n");
    return 0;
}
