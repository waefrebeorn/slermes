/* gate: real__agent_prompt_caching_py___flat_model -- new port (src/agent/prompt_caching_model.c).
 * Prints the flat model id in brackets so empty output is visible as [] rather than as a blank line, which would
 * otherwise be indistinguishable from a crashed run in the cup stream.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char *pc_flat_model(const char *model, char *out, size_t cap);

static void trace_one(const char *input) {
    WCUP_BEGIN("_flat_model");
    char buf[512];
    const char *r = pc_flat_model(input, buf, sizeof buf);
    WCUP_VALSTR(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_flat_model");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _flat_model <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
