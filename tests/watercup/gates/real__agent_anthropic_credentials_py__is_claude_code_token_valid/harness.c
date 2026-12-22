/* gate: is_claude_code_token_valid
 * Wired harness: calls is_claude_code_token_valid
 * (src/agent/provider_anthropic.c) over the fixture creds object.
 * The previous harness echoed the fixture expected field.
 * Missing/non-object creds pass NULL (twin: fx.get("creds") or {}
 * -> {} -> False; C NULL -> false, same rendering).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool is_claude_code_token_valid(json_t *creds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_claude_code_token_valid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *creds = fx ? json_obj_get(fx, "creds") : NULL;
        bool hit = is_claude_code_token_valid(creds);
        WCUP_VALSTR(hit ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_claude_code_token_valid");
    }
    return 0;
}
