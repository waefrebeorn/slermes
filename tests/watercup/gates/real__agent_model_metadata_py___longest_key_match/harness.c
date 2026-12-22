/* gate: real__agent_model_metadata_py___longest_key_match
 *
 * Fixture: {"table":[[key,value],...] IN TABLE ORDER, "model":"..."}. Prints "key=value" or NONE.
 *
 * The order matters twice: longest key first so gpt-5.4-mini beats its gpt-5 catch-all, and --
 * because Python's sorted(..., reverse=True) is STABLE -- equal-length keys keep TABLE ORDER, so a
 * table listing "ai-glm" before "glm-5" must answer "ai-glm" even though both fit the slug.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern json_t *mm_longest_key_match(const json_t *table, const char *model_lower,
                                    char *key_out, size_t key_cap);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _longest_key_match <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_longest_key_match");
        json_t *spec = json_parse(argv[i], NULL);
        json_t *pairs = spec ? json_obj_get(spec, "table") : NULL;
        json_t *table = json_object();
        for (size_t q = 0; pairs && q < pairs->c.count; q++) {
            json_t *pair = pairs->c.items[q];
            if (!pair || pair->type != JSON_ARRAY || pair->c.count < 2) continue;
            json_set(table, pair->c.items[0]->str_val, json_copy(pair->c.items[1]));
        }
        char key[256];
        json_t *hit = mm_longest_key_match(table, spec ? json_get_str(spec, "model", "") : "",
                                           key, sizeof key);
        char buf[512];
        if (hit) {
            char *v = json_serialize(hit);
            snprintf(buf, sizeof buf, "%s=%s", key, v ? v : "null");
            free(v);
            WCUP_VALSTR(buf);
        } else {
            WCUP_VALSTR("NONE");
        }
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(table);
        json_free(spec);
        WCUP_END("_longest_key_match");
    }
    return 0;
}
