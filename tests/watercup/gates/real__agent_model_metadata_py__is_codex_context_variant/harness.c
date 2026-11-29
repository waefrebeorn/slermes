/* gate: real__agent_model_metadata_py__is_codex_context_variant -- real port (src/agent/model_metadata.c).
 *
 * Was a GAP sentinel over an implementation that exists; routes through is_codex_900k_base, whose eligible-base
 * table was found to be a generation behind in the sibling gate (gpt-6 bases were all excluded).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool is_codex_context_variant(const char *model);

static void trace_one(const char *input) {
    WCUP_BEGIN("is_codex_context_variant");
    bool r = is_codex_context_variant(input);
    WCUP_VALSTR(r ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("is_codex_context_variant");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s is_codex_context_variant <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
