/* gate: resolve_guard_settings
 *
 * LIVE returns (enabled: bool, threshold: Decimal); the C entry writes both through out-params. The cup carries
 * both fields, so a correct `enabled` cannot hide a wrong threshold.
 *
 * One fixture is deliberately a case-mismatch ("FALSE"): LIVE lowercases the string form, the C string branch
 * compares exactly -- if that diverges, the cup must say so rather than the gate staying green.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern bool resolve_guard_settings(const json_t *section, bool *out_enabled, double *out_threshold);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <section json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *sec = json_parse(argv[i], NULL);
        bool en = false;
        double th = 0;
        WCUP_BEGIN("resolve_guard_settings");
        resolve_guard_settings(sec, &en, &th);
        char line[128];
        snprintf(line, sizeof line, "en=%d;th=%.10g", en ? 1 : 0, th);
        WCUP_VALSTR(line);
        if (sec) json_free(sec);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_guard_settings");
    }
    return 0;
}
