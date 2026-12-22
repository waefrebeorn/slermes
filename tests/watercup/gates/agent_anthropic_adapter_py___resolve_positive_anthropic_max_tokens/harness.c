/* gate: agent_anthropic_adapter_py___resolve_positive_anthropic_max_tokens
 * Typed-value harness: fixtures are {"v": <typed JSON value>}.
 * bool/null/string values render 0 without calling (mirrors
 * Python's isinstance exclusion at the typed boundary -- the
 * C port takes a double and cannot see bool). Numbers call
 * anthropic_resolve_positive_max_tokens(double).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int anthropic_resolve_positive_max_tokens(double value);

static void trace_one(const char *input) {
    WCUP_BEGIN("anthropic_resolve_positive_max_tokens");
    char *err = NULL;
    json_t *fx = json_parse(input, &err);
    int result = 0;
    const json_t *v = fx ? json_obj_get(fx, "v") : NULL;
    if (v && v->type == JSON_NUMBER) {
        result = anthropic_resolve_positive_max_tokens(v->num_val);
    }
    WCUP_VALINT(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("anthropic_resolve_positive_max_tokens");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s anthropic_resolve_positive_max_tokens <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
