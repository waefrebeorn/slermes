/* generated (gen2 seam): da_detect_https <- hermes_cli/dashboard_auth/cookies.py:detect_https — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool da_detect_https(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("da_detect_https");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("da_detect_https"); continue; }
        int r = da_detect_https(fx) ? 1 : 0;
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("da_detect_https");
    }
    return 0;
}
