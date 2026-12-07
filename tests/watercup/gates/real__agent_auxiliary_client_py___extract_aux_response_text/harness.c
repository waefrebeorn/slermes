/* gate: _extract_aux_response_text */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_extract_aux_response_text_core(const json_t *response);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_aux_response_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_extract_aux_response_text_core(json_obj_get(fx, "response"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_aux_response_text");
    }
    return 0;
}
