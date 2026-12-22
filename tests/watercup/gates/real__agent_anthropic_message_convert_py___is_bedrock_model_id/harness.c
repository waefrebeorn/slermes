/* gate: _is_bedrock_model_id
 * Wired harness: calls is_bedrock_model_id (provider_anthropic.c).
 * The previous harness echoed the fixture expected field.
 * Model resolution mirrors the twin: falsy/missing ->
 * "anthropic.claude-x". Result renders Python True/False.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool is_bedrock_model_id(const char *model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_bedrock_model_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "model") : NULL;
        const char *model = (mv && mv->type == JSON_STRING && mv->str_val && mv->str_val[0]) ? mv->str_val : "anthropic.claude-x";
        WCUP_VALSTR(is_bedrock_model_id(model) ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_bedrock_model_id");
    }
    return 0;
}
