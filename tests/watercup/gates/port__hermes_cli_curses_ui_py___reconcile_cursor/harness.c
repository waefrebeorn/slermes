/* gate: port__hermes_cli_curses_ui_py___reconcile_cursor — traced copy of curses_reconcile_cursor (scalar_outparam) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"
#include "json.h"
extern void json_free(json_t *);
extern char *json_serialize(const json_t *);
extern json_t *json_parse(const char *, char **);


extern void curses_reconcile_cursor(json_t *filtered, int cursor, int *out_cursor, int *out_pos);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s curses_reconcile_cursor <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("curses_reconcile_cursor");
        /* Fixture {"filtered": [...], "cursor": n}; render
         * "cursor,pos" combined, mirroring the twin. */
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *filt = fx ? json_obj_get(fx, "filtered") : NULL;
        const json_t *cv = fx ? json_obj_get(fx, "cursor") : NULL;
        int cursor = cv ? (int)json_number_value(cv) : 0;
        int oc = 0, op = 0;
        curses_reconcile_cursor(filt, cursor, &oc, &op);
        char _b[64];
        snprintf(_b, sizeof(_b), "%d,%d", oc, op);
        WCUP_VALSTR(_b);
        free(err);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("curses_reconcile_cursor");
    }
    return 0;
}
