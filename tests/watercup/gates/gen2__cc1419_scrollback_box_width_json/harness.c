/* generated (gen2 seam): cc1419_scrollback_box_width_json <- hermes_cli/cli_status_bar_mixin.py:_scrollback_box_width — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char * cc1419_scrollback_box_width_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cc1419_scrollback_box_width_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("cc1419_scrollback_box_width_json"); continue; }
        char * r = cc1419_scrollback_box_width_json(fx);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("cc1419_scrollback_box_width_json");
    }
    return 0;
}
