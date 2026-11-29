/* gate: real__tools_registry_py___bound_error_text -- real port (src/tools/registry_error_text.c).
 * Prints the bounded text as hex so a truncated UTF-8 character cannot compare equal as a replacement glyph.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *registry_bound_error_text(const char *text);

static void trace_one(const char *input) {
    WCUP_BEGIN("_bound_error_text");
    char *r = registry_bound_error_text(input);
    if (!r) {
        WCUP_VALSTR("NULL");
    } else {
        size_t n = strlen(r);
        char *hex = (char *)malloc(n * 2 + 1);
        if (!hex) { WCUP_VALSTR("OOM"); }
        else {
            for (size_t i = 0; i < n; i++) snprintf(hex + i * 2, 3, "%02x", (unsigned char)r[i]);
            hex[n * 2] = 0;
            WCUP_VALSTR(hex);
            free(hex);
        }
        free(r);
    }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_bound_error_text");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _bound_error_text <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
