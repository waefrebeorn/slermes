/* gate: real__agent_model_metadata_py__strip_codex_context_variant_suffix -- real port (src/agent/model_metadata.c).
 *
 * Was a GAP sentinel over an implementation that exists; routes through is_codex_900k_base, whose eligible-base
 * table was found to be a generation behind in the sibling gate (gpt-6 bases were all excluded).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern char *strip_codex_context_variant_suffix(const char *model);

static void trace_one(const char *input) {
    WCUP_BEGIN("strip_codex_context_variant_suffix");
    char *r = strip_codex_context_variant_suffix(input);
    WCUP_VALSTR(r ? r : "<NULL>");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("strip_codex_context_variant_suffix");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s strip_codex_context_variant_suffix <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
