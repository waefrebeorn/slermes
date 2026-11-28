/* gate: port__gateway_shutdown_forensics_py___signal_name -- port of
 * gateway/shutdown_forensics.py::_signal_name
 *
 * Python answers "UNKNOWN" for None, str(sig) when int() fails, and otherwise the table lookup with an
 * f"signal#{sig}" default. The table is built from getattr(signal, name) at import, so a name only exists
 * if THAT interpreter defines it: CPython on Windows has only SIGTERM and SIGINT from the tuple, while
 * MinGW's headers still define SIGHUP -- which is why the port must mirror the interpreter, not the C
 * library.
 *
 * This harness used to carry its own copy of the switch ("cross-TU extern can't reach it" -- the function
 * was static). A gate testing a duplicate proves nothing about the port, so forensics_signal_name is now
 * exported and called directly here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern const char *forensics_signal_name(int sig, char *buf, size_t buf_size);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s forensics_signal_name <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("forensics_signal_name");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    char _buf[64];
    const char *result = forensics_signal_name((int)strtol(argv[i], NULL, 10), _buf, sizeof(_buf));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("forensics_signal_name");
    }
    return 0;
}
