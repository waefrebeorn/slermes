/* gate: agent_context_compressor_sanitize_tool_pairs
 * Wired harness (was a 224-line branch-ladder traced copy).
 * Calls cc_sanitize_tool_pairs (now composing
 * classify_tool_call_orphans) and renders its serialized
 * output verbatim. Fixtures hex-wrapped (wc_fast argv
 * quoting desyncs on long JSON). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

char *cc_sanitize_tool_pairs(const char *messages_json);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_sanitize_tool_pairs");
    char *owned = NULL;
    const char *input = arg;
    const char *mh = strstr(arg, "messages_hex");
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
    char *out = cc_sanitize_tool_pairs(input);
    WCUP_VALSTR(out ? out : "[]");
    free(out);
    free(owned);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_sanitize_tool_pairs");
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s cc_sanitize_tool_pairs <fixture>...\n", argv[0]);
        return 2;
    }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
