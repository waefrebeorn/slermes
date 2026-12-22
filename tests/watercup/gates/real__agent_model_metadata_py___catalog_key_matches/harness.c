/* gate: real__agent_model_metadata_py___catalog_key_matches
 *
 * Fixture: {"key":"...","model":"..."} (both already lowercase, as the caller passes them).
 * Prints 1/0.
 *
 * Two matching regimes meet here:
 *   - BOUNDARY-MATCHED prefixes ("solar-") fold a hyphenated generation ("solar-pro-5" ->
 *     "solar-pro5") and then require the key to be followed by - : . @ or end (or, for a key
 *     ending in '-', a lineup letter as the last path segment);
 *   - everything else is a plain substring test OR a version-normalisation test, so "glm-5.3"
 *     hits the relay slug "z-ai-glm-5-3".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int mm_catalog_key_matches(const char *key, const char *model_lower);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _catalog_key_matches <{\"key\":..,\"model\":..}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_catalog_key_matches");
        json_t *spec = json_parse(argv[i], NULL);
        const char *key = spec ? json_get_str(spec, "key", "") : "";
        const char *model = spec ? json_get_str(spec, "model", "") : "";
        WCUP_VALSTR(mm_catalog_key_matches(key, model) ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("_catalog_key_matches");
    }
    return 0;
}
