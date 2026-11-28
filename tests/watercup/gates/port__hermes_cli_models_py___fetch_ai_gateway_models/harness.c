/* gate: port__hermes_cli_models_py___fetch_ai_gateway_models — traced copy of _fetch_ai_gateway_models (scalar_multi) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern char * _fetch_ai_gateway_models(double timeout_sec);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _fetch_ai_gateway_models <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fetch_ai_gateway_models");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    char * result = _fetch_ai_gateway_models(strtod(argv[i], NULL));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", result ? result : "");
    WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fetch_ai_gateway_models");
    }
    return 0;
}
