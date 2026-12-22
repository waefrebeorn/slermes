/* gate: normalize_model_name
 * Wired harness: calls normalize_model_name (provider_anthropic.c,
 * preserve_dots=false like the twin). The previous harness echoed
 * the fixture expected field. Model resolution mirrors the twin:
 * falsy/missing -> "claude-opus-4.6".
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *normalize_model_name(const char *model, bool preserve_dots);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_model_name");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "model") : NULL;
        const char *model = (mv && mv->type == JSON_STRING && mv->str_val && mv->str_val[0]) ? mv->str_val : "claude-opus-4.6";
        char *res = normalize_model_name(model, false);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("normalize_model_name");
    }
    return 0;
}
