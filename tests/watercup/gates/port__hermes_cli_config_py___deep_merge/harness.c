/* gate: port__hermes_cli_config_py___deep_merge
 *
 * _deep_merge(base, override) dict-merge gate. Fixtures are
 * "BASE_JSON|OVERRIDE_JSON"; both sides parse, merge, and pack the
 * compact JSON dump (insertion order: base copy, then override keys --
 * the order LIVE's base.copy()+items loop produces).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_deep_merge(const json_t *base, const json_t *override);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _deep_merge <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_deep_merge");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *base_s = NULL, *over_s = NULL;
        if (bar) {
            base_s = strndup(fix, (size_t)(bar - fix));
            over_s = strdup(bar + 1);
        }
        char *err = NULL;
        json_t *base = base_s ? json_parse(base_s, &err) : NULL;
        json_t *over = over_s ? json_parse(over_s, &err) : NULL;
        json_t *res = (base && over) ? config_py_deep_merge(base, over) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (base) json_free(base);
        if (over) json_free(over);
        free(base_s); free(over_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_deep_merge");
    }
    return 0;
}
