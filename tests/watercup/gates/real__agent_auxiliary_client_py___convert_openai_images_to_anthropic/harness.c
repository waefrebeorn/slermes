/* gate: _convert_openai_images_to_anthropic */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_convert_openai_images_core(const json_t *messages);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_convert_openai_images_to_anthropic");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_convert_openai_images_core(json_obj_get(fx, "messages"));
        char pack[32768];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_convert_openai_images_to_anthropic");
    }
    return 0;
}
