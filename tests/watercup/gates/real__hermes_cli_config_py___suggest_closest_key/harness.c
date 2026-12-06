/* gate: *_suggest_closest_key
 *
 * Fixtures are "KEY|cand1,cand2,...". Pack: suggestion or "none"
 * (LIVE get_close_matches over sorted candidates, n=1, cutoff=0.6).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *config_py_suggest_closest_key(const char *key, const json_t *candidates);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _suggest_closest_key <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_suggest_closest_key");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *key_s = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        json_t *cands = json_array();
        if (bar) {
            const char *p = bar + 1;
            while (1) {
                const char *comma = strchr(p, ',');
                char *tok = comma ? strndup(p, (size_t)(comma - p)) : strdup(p);
                json_append(cands, json_string(tok ? tok : ""));
                free(tok);
                if (!comma) break;
                p = comma + 1;
            }
        }
        char *res = config_py_suggest_closest_key(key_s, cands);
        WCUP_VALSTR(res ? res : "none");
        free(res); free(key_s);
        json_free(cands);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_suggest_closest_key");
    }
    return 0;
}
