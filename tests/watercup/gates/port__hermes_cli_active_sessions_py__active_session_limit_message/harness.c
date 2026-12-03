/* gate: active_session_limit_message — the refusal text, including the holder detail upstream added.
 * Fixture: {"active": 3, "max": 4, "entries": [{...}], "now": 1700000000}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *activesess_limit_message(int active_count, int max_sessions, const char *entries_json,
                                     double now);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s active_session_limit_message <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("active_session_limit_message");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;
        if (in && in->type == JSON_OBJECT) {
            int active = (int)json_get_num(in, "active", 0);
            int maxs = (int)json_get_num(in, "max", 0);
            double now = json_get_num(in, "now", 0.0);
            json_t *entries = json_obj_get(in, "entries");
            char *etxt = entries ? json_dumps_default(entries) : NULL;
            owned = activesess_limit_message(active, maxs, etxt ? etxt : "[]", now);
            free(etxt);
            if (owned) res = owned;
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("active_session_limit_message");
        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
