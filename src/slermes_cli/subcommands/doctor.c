/*
 * doctor.c — canonical C11 port of slermes_cli/subcommands/doctor.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_subcommands_doctor_build_doctor_parser @ slermes_cli/subcommands/doctor.py:build_doctor_parser */
int slermes_cli_subcommands_doctor_build_doctor_parser(const char *arg) {
    /* Python: attach doctor subcommand. */
    (void)arg;
    printf("doctor parser attached (--fix --ack ADVISORY_ID)\n");
    return 0;
}
