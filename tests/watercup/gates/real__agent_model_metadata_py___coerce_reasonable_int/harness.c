/* gate: real__agent_model_metadata_py___coerce_reasonable_int
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/provider_metadata.c::coerce_reasonable_int.
 *
 * Python: reject bool; int(value.strip().replace(",", "")) inside try/except; then
 * `minimum <= result <= maximum` (both inclusive, BOTH configurable). int() on a
 * string accepts surrounding whitespace (all of it), an optional sign, and single
 * underscores BETWEEN digits. The C used to skip only leading spaces/tabs, choke on
 * a trailing newline, and reject every underscore.
 *
 * Fixture: {"value": "<text>", "minimum": <int|null>, "maximum": <int|null>}.
 * The harness passes the VALUE as text; JSON numbers/bools reach this function
 * through _extract_first_int, which its own gate covers.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern int coerce_reasonable_int(const char *value, int minimum, int maximum);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _coerce_reasonable_int <case-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_reasonable_int");
        json_t *c = json_parse(argv[i], NULL);
        const char *v = c ? json_get_str(c, "value", "") : "";
        int mn = 1024, mx = 10000000;
        if (c) {
            json_t *a = json_obj_get(c, "minimum"), *b = json_obj_get(c, "maximum");
            if (a && a->type == JSON_NUMBER) mn = (int)a->num_val;
            if (b && b->type == JSON_NUMBER) mx = (int)b->num_val;
        }
        int r = coerce_reasonable_int(v, mn, mx);
        char txt[32];
        if (r < 0) snprintf(txt, sizeof txt, "null"); else snprintf(txt, sizeof txt, "%d", r);
        WCUP_VALSTR(txt);
        if (c) json_free(c);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_coerce_reasonable_int");
    }
    return 0;
}
