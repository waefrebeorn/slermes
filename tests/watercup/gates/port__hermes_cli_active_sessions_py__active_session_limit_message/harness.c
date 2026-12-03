/* gate: port__hermes_cli_active_sessions_py__active_session_limit_message — traced copy of hermes_cli_active_sessions_active_session_limit_message (int_str) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern int hermes_cli_active_sessions_active_session_limit_message(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_active_sessions_active_session_limit_message <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_active_sessions_active_session_limit_message");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_cap = tmpfile();
    if (_cap) dup2(fileno(_cap), 1);
    /* Python: active_session_limit_message(active_count, max_sessions, entries=None).
     * The port takes the pair as one "active\tmax" string, so build it from this input and
     * the neighbour the twin also pairs it with -- passing argv[i] raw sent "0" with no tab
     * and the port answered its generic message for every case. */
    char argbuf[128];
    snprintf(argbuf, sizeof argbuf, "%d\t%s",
             (int)strtol(argv[i], NULL, 10),
             argv[2 + (i - 2 + 1) % (argc - 2)]);
    int result = hermes_cli_active_sessions_active_session_limit_message(argbuf);
    fflush(stdout);
    if (_cap) {
        dup2(_sv, 1); close(_sv);
        rewind(_cap);
        char _ob[4096]; size_t _on = 0; int _ch;
        while ((_ch = fgetc(_cap)) != EOF && _on < sizeof(_ob) - 1)
            _ob[_on++] = (char)_ch;
        _ob[_on] = '\0';
        /* strip the trailing newline the port emits */
        while (_on && (_ob[_on-1] == '\n' || _ob[_on-1] == '\r'))
            _ob[--_on] = '\0';
        WCUP_VALSTR(_ob);
        fclose(_cap);
    }


        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_active_sessions_active_session_limit_message");
    }
    return 0;
}
