/* gate: _recover_aux_response_message */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_recover_aux_response_message_core(const json_t *response);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_recover_aux_response_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_recover_aux_response_message_core(json_obj_get(fx, "response"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_recover_aux_response_message");
    }
    return 0;
}
