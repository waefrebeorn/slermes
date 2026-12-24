/* generated (gen2 seam): cu_format_radio_item_ansi_json <- hermes_cli/curses_ui.py:format_radio_item_ansi — fixture = JSON object keyed by Python param names */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char * cu_format_radio_item_ansi_json(const json_t *fx);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cu_format_radio_item_ansi_json");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { WCUP_VALSTR("null"); char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup); WCUP_END("cu_format_radio_item_ansi_json"); continue; }
        char * r = cu_format_radio_item_ansi_json(fx);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("cu_format_radio_item_ansi_json");
    }
    return 0;
}
