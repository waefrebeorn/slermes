/* gate: port__agent_anthropic_adapter_py___resolve_positive_anthropic_max_tokens — traced copy of anthropic_resolve_positive_max_tokens (int_int) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern int anthropic_resolve_positive_max_tokens(int value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s anthropic_resolve_positive_max_tokens <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("anthropic_resolve_positive_max_tokens");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    int result = anthropic_resolve_positive_max_tokens((int)strtol(argv[i], NULL, 10));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    char buf[32];
    if (result > 0) snprintf(buf, sizeof(buf), "%d", result); else buf[0] = 0;   /* Python answers None */
    WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("anthropic_resolve_positive_max_tokens");
    }
    return 0;
}
