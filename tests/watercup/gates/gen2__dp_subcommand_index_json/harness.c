/* generated (gen2 seam): dp_subcommand_index_json <- hermes_cli/dashboard_procs.py:_dashboard_subcommand_index — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern long dp_subcommand_index_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("dp_subcommand_index_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("dp_subcommand_index_json"); continue; }
        long r = (long)dp_subcommand_index_json(fx);
        WCUP_VALINT(r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("dp_subcommand_index_json");
    }
    return 0;
}
