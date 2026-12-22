/* gate: real__agent_model_metadata_py___skip_persistent_context_cache
 *
 * Fixture: {"base_url":"...", "provider": "..." | null}. Prints 1/0. The provider comparison is
 * strip().lower(), so " LMStudio " skips and "lmstudio-x" does not; a null provider is "".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int mm_skip_persistent_context_cache(const char *base_url, const char *provider);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _skip_persistent_context_cache <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_skip_persistent_context_cache");
        json_t *spec = json_parse(argv[i], NULL);
        const char *url = spec ? json_get_str(spec, "base_url", "") : "";
        json_t *pv = spec ? json_obj_get(spec, "provider") : NULL;
        const char *prov = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
        int r = mm_skip_persistent_context_cache(url, prov);
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("_skip_persistent_context_cache");
    }
    return 0;
}
