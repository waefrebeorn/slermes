/* gate: port__hermes_cli_active_sessions_py__format_age -- port of hermes_cli/active_sessions.py::format_age
 *
 * Python:
 *     minutes = max(0, int(seconds // 60))
 *     if minutes < 60: return f"{minutes}m"
 *     hours, minutes = divmod(minutes, 60)
 *     return f"{hours}h" if not minutes else f"{hours}h{minutes}m"
 *
 * The previous harness was a BUILD FAIL (called the port with no arguments) AND emitted only literal
 * cups, so it could never have measured anything. This one drives the real function and cups its return.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern char *activesess_format_age(double seconds);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s activesess_format_age <seconds>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("activesess_format_age");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    char *result = activesess_format_age(strtod(argv[i], NULL));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR(result ? result : "");
    free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("activesess_format_age");
    }
    return 0;
}
