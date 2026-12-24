/* generated (gen2 seam): dp_is_ephemeral_port_zero_json <- hermes_cli/dashboard_procs.py:_is_ephemeral_port_zero_backend — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool dp_is_ephemeral_port_zero_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("dp_is_ephemeral_port_zero_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("dp_is_ephemeral_port_zero_json"); continue; }
        int r = dp_is_ephemeral_port_zero_json(fx) ? 1 : 0;
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("dp_is_ephemeral_port_zero_json");
    }
    return 0;
}
