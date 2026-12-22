/* gate: real__agent_model_metadata_py___stale_pre_catalog_cache_entry
 *
 * Fixture: {"model":"...","cached":N}. Prints 1/0.
 *
 * This is the guard that refuses a persisted window left over from before the catalogue existed:
 * the model resolves LONGEST-KEY-FIRST to one of the pre-catalog stale keys, and the cached value
 * is <= the largest SHORTER matching catch-all (or the 256K fallback). Get it wrong in either
 * direction and a STALE entry is either trusted forever or a valid one is thrown away.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int stale_pre_catalog_cache_entry(const char *model, long long cached);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness stale_pre_catalog_cache_entry <{\"model\":..,\"cached\":N}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_stale_pre_catalog_cache_entry");
        json_t *spec = json_parse(argv[i], NULL);
        const char *model = spec ? json_get_str(spec, "model", "") : "";
        long long cached = spec ? (long long)json_get_num(spec, "cached", 0) : 0;
        int r = stale_pre_catalog_cache_entry(model, cached);
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("_stale_pre_catalog_cache_entry");
    }
    return 0;
}
