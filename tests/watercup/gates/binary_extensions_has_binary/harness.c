/* gate: binary_extensions_has_binary — calls the PORT.
 *
 * This harness used to carry its own 50-entry copy of BINARY_EXTENSIONS and emit the EXTENSION STRING
 * as the cup (WCUP_VALSTR(ext)) while the twin renders "1"/"0", so every fixture mismatched for two
 * reasons that had nothing to do with the port: the cup was the wrong quantity, and the set was a
 * hand-kept subset (the live BINARY_EXTENSIONS has 93 entries and SQLite sidecar handling).
 *
 * The faithful implementation is src/tools/binary_extensions.c
 * (tools_binary_extensions_has_binary_extension). Ask it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int tools_binary_extensions_has_binary_extension(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s has_binary_extension <path>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("has_binary_extension");
        int r = tools_binary_extensions_has_binary_extension(argv[i]);
        char buf[8];
        snprintf(buf, sizeof buf, "%d", r ? 1 : 0);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("has_binary_extension");
    }
    return 0;
}
