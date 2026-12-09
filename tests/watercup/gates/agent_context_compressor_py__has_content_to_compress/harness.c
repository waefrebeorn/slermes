/* gate: agent_context_compressor_py__has_content_to_compress — traced copy of cc_has_content_to_compress */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool cc_has_content_to_compress(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("cc_has_content_to_compress");
    /* hex-wrapped fixture {"messages_hex": ...} (wc_fast argv
     * quoting desyncs on long JSON with spaces) */
    char *owned = NULL;
    const char *mh = strstr(input, "\"messages_hex\"");
    if (mh) {
        const char *h = strchr(mh, ':');
        if (h) {
            h++;
            while (*h == ' ' || *h == '"') h++;
            size_t hl = 0;
            while (h[hl] && h[hl] != '"') hl++;
            owned = malloc(hl / 2 + 1);
            size_t bi = 0;
            for (size_t i = 0; i + 1 < hl; i += 2) {
                unsigned int v = 0;
                sscanf(h + i, "%2x", &v);
                owned[bi++] = (char)v;
            }
            owned[bi] = '\0';
            input = owned;
        }
    }
    bool result = cc_has_content_to_compress(input);
    free(owned);
    WCUP_VALSTR(result ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_has_content_to_compress");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_has_content_to_compress <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
