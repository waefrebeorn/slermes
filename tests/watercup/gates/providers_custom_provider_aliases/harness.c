/* gate: providers_custom_provider_aliases
 * links the REAL C port: src/hermes_cli/providers.c::hermes_cli_providers_custom_provider_aliases
 * LIVE twin: hermes_cli/providers.py::custom_provider_aliases
 *
 * OBSERVABLE = the alias set as a sorted '|'-joined string (the reference returns a frozenset, so order is
 * arbitrary; sorting is what makes the comparison stable on both sides).
 *
 * What this gate used to be: a "traced copy ... body inlined verbatim" of the port (it never linked the port
 * itself), a B1..B4 rung ladder the twin had to reproduce, and a twin that folded str(frozenset) -- an
 * unordered repr. The corpus was hello/world/''/test123/NULL with no tab, so provider_key was never populated
 * and the "custom:" identity branch never ran.
 *
 * Fixtures: "<display_name>\t<provider_key>" with a literal backslash-t (decoded here so argv survives).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

char *hermes_cli_providers_custom_provider_aliases(const char *arg);

static void decode_escapes(char *s) {
    char *o = s;
    for (char *p = s; *p; p++) {
        if (p[0] == '\\' && p[1] == 't') { *o++ = '\t'; p++; }
        else *o++ = *p;
    }
    *o = '\0';
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <display\tkey>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("custom_provider_aliases");
        char *arg = strdup(strcmp(argv[i], "NULL") == 0 ? "" : argv[i]);
        decode_escapes(arg);
        char *out = hermes_cli_providers_custom_provider_aliases(arg);
        WCUP_VALSTR(out ? out : "");
        if (out) free(out);
        free(arg);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("custom_provider_aliases");
    }
    return 0;
}
