/* gate: summarize_holders — the holder phrase, with `now` injected so the age is comparable.
 * Fixture: {"entries": [{...}], "now": 1700000000}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *activesess_summarize_holders_json(const char *entries_json, double now);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s summarize_holders <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("summarize_holders");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;
        if (in && in->type == JSON_OBJECT) {
            json_t *entries = json_obj_get(in, "entries");
            double now = json_get_num(in, "now", 0.0);
            char *etxt = entries ? json_dumps_default(entries) : NULL;
            owned = activesess_summarize_holders_json(etxt ? etxt : "[]", now);
            free(etxt);
            if (owned) res = owned;
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("summarize_holders");
        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
