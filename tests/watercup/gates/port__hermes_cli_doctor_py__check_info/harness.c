/* gate: port__hermes_cli_doctor_py__check_info — traced copy of doctor_check_info (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void doctor_check_info(const char *text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s doctor_check_info <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("doctor_check_info");
        /* Capture the printed line (the fn's observable output),
         * strip the trailing newline, like the twin. */
        fflush(stdout);
        int _sv = dup(1);
        FILE *_cap = tmpfile();
        if (_cap) dup2(fileno(_cap), 1);
        doctor_check_info(argv[i]);
        fflush(stdout);
        char capbuf[1024];
        capbuf[0] = '\0';
        if (_cap) {
            dup2(_sv, 1); close(_sv);
            fflush(_cap);
            rewind(_cap);
            size_t nr = fread(capbuf, 1, sizeof(capbuf) - 1, _cap);
            capbuf[nr] = '\0';
            fclose(_cap);
            size_t L = strlen(capbuf);
            if (L > 0 && capbuf[L - 1] == '\n') capbuf[L - 1] = '\0';
        }
        WCUP_VALSTR(capbuf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("doctor_check_info");
    }
    return 0;
}
