/* gate: real__agent_model_metadata_py___add_model_aliases
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/provider_metadata.c::add_model_aliases.
 *
 * Python mutates the cache in place:
 *   cache[model_id] = entry
 *   if "/" in model_id: cache.setdefault(model_id.split("/", 1)[1], entry)
 * The observation is the RESULTING cache (serialised), so key set AND order both
 * matter: the primary is written first, then the alias.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern void add_model_aliases(json_t *cache, const char *model_id, json_t *entry);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _add_model_aliases <case-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_add_model_aliases");
        json_t *case_obj = json_parse(argv[i], NULL);
        char *out = NULL;
        if (case_obj && case_obj->type == JSON_OBJECT) {
            json_t *cache = json_obj_get(case_obj, "cache");
            json_t *entry = json_obj_get(case_obj, "entry");
            const char *mid = json_get_str(case_obj, "model_id", "");
            json_t *c2 = (cache && cache->type == JSON_OBJECT) ? json_copy(cache) : json_object();
            json_t *e = entry ? json_copy(entry) : json_object();
            add_model_aliases(c2, mid ? mid : "", e);
            json_free(e);
            out = json_serialize(c2);
            json_free(c2);
        }
        WCUP_VALSTR(out ? out : "{}");
        free(out);
        if (case_obj) json_free(case_obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_add_model_aliases");
    }
    return 0;
}
