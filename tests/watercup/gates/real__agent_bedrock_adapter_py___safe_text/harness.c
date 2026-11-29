/* gate: real__agent_bedrock_adapter_py___safe_text -- real port (src/agent/bedrock_adapter.c).
 * Was a GAP sentinel over an implementation that was already correct apart from one whitespace class ( and ).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *agent_bedrock_adapter_u_safe_text(const char *arg);

static void trace_one(const char *input) {
    WCUP_BEGIN("_safe_text");
    char *r = agent_bedrock_adapter_u_safe_text(input);
    WCUP_VALSTR(r ? r : "<NULL>");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_safe_text");
    free(r);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _safe_text <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
