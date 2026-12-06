/* gate: real__hermes_cli_config_py___merge_partial_save
 *
 * _merge_partial_save(raw, override) gate. Fixtures are
 * "RAW_JSON|OVERRIDE_JSON"; pack is the compact dump in LIVE key order
 * (override copy first, raw-only keys appended; shared sections merge
 * via _deep_merge(raw_section, override_section)).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_merge_partial_save(const json_t *raw, const json_t *override);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _merge_partial_save <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_merge_partial_save");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *raw_s = bar ? strndup(fix, (size_t)(bar - fix)) : NULL;
        char *err = NULL;
        json_t *raw = raw_s ? json_parse(raw_s, &err) : NULL;
        json_t *over = bar ? json_parse(bar + 1, &err) : NULL;
        json_t *res = (raw && over) ? config_py_merge_partial_save(raw, over) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (raw) json_free(raw);
        if (over) json_free(over);
        free(raw_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_merge_partial_save");
    }
    return 0;
}
