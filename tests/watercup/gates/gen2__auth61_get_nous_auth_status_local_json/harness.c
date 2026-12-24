/* generated (gen2 seam): auth61_get_nous_auth_status_local_json <- hermes_cli/auth_nous.py:get_nous_auth_status_local — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char * auth61_get_nous_auth_status_local_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("auth61_get_nous_auth_status_local_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("auth61_get_nous_auth_status_local_json"); continue; }
        char * r = auth61_get_nous_auth_status_local_json(fx);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("auth61_get_nous_auth_status_local_json");
    }
    return 0;
}
