/* gate: port__hermes_cli_config_py__get_missing_env_vars — traced copy of cfg_get_missing_env_vars (void) */
/* The port exists as char *cfg_get_missing_env_vars(const char *required_json) in
 * src/hermes_cli/config_ports.c -- the harness still declared `int f(const char*)`
 * and called it with no arguments, so it never compiled and the gate reported NO
 * HARNESS instead of a verdict.
 *
 * The fixture is boolean (required_only); Python takes the bool, the port takes the
 * json text of it, so the harness passes "1"/"0" the same way the runner does. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

char *cfg_get_missing_env_vars(const char *required_json);

static void trace_one(const char *input) {
    WCUP_BEGIN("cfg_get_missing_env_vars");
    char *out = cfg_get_missing_env_vars(input);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cfg_get_missing_env_vars");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cfg_get_missing_env_vars <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
