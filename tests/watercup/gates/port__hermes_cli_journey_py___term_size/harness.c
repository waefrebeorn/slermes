/* gate: port__hermes_cli_journey_py___term_size — traced copy of hermes_cli_journey_u_term_size (int_str) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern int hermes_cli_journey_u_term_size(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_journey_u_term_size <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_journey_u_term_size");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_cap = tmpfile();
    if (_cap) dup2(fileno(_cap), 1);
    /* The runner crosses arguments: parameter j of row i is
     * argv[2 + (i - 2 + j) % n], and _coerce_param does the same for the twin.
     * Passing only argv[i] gave the port no height at all. */
    char _pair[512];
    int _idx = i - 2, _n = argc - 2;
    snprintf(_pair, sizeof _pair, "%s\t%s", argv[i], argv[2 + (_idx + 1) % (_n > 0 ? _n : 1)]);
    int result = hermes_cli_journey_u_term_size(_pair);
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
        WCUP_END("hermes_cli_journey_u_term_size");
    }
    return 0;
}
