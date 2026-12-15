/* gate: port__tools_discord_tool_py___discord_request — traced copy of discord_request (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void * discord_request(const char *method, const char *endpoint, const char *body);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s discord_request <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 0; i < n; i++) {
        const char *m = argv[2 + i];
        const char *e = argv[2 + (i + 1) % n];
        const char *b = argv[2 + (i + 2) % n];
        WCUP_BEGIN("discord_request");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    discord_request(m, e, b);
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR("void");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("discord_request");
    }
    return 0;
}
