/* gate: _translate_anthropic_response_format */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_translate_anthropic_response_format_core(json_t *kwargs, const json_t *response_format);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_translate_anthropic_response_format");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *kw = json_obj_get(fx, "kwargs");
        json_t *kwc = kw ? json_copy(kw) : json_object();
        char *rr = auxc_translate_anthropic_response_format_core(kwc, json_obj_get(fx, "format"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        json_free(kwc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_translate_anthropic_response_format");
    }
    return 0;
}
