/* gate: real__agent_model_metadata_py___extract_pricing
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/provider_metadata.c::provider_extract_pricing, rewritten
 * against Python _extract_pricing.
 *
 * Order matters and is pinned here:
 *   1. Novita keys -> per-token strings, divided TWICE (v/10_000/1_000_000), so a
 *      1-ulp difference from v/1e10 shows up as a different cup.
 *   2. metadata.pricing (DeepInfra) -> per-token strings, v/1_000_000.
 *   3. Alias walk over EVERY nested dict in DFS order: the first mapping with a
 *      hit wins, the first alias in each group wins, and the VALUE is copied
 *      AS-IS (a number stays a number unless the unit rescale applies); that
 *      mapping's own "unit" drives _normalize_token_rates.
 * Fixtures include a pricing block three levels deep (the old body walked only
 * two) and a cache_write_1h-only payload (the old alias table had no such group).
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern json_t *provider_extract_pricing(const json_t *payload);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _extract_pricing <payload-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_pricing");
        json_t *payload = json_parse(argv[i], NULL);
        json_t *r = provider_extract_pricing(payload);
        char *txt = r ? json_serialize(r) : NULL;
        WCUP_VALSTR(txt ? txt : "{}");
        free(txt);
        if (r) json_free(r);
        if (payload) json_free(payload);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_extract_pricing");
    }
    return 0;
}
