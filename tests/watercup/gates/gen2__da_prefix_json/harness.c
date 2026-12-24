/* generated (gen2 seam): da_prefix_json <- hermes_cli/dashboard_auth/routes.py:_prefix — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char * da_prefix_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("da_prefix_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("da_prefix_json"); continue; }
        char * r = da_prefix_json(fx);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("da_prefix_json");
    }
    return 0;
}
