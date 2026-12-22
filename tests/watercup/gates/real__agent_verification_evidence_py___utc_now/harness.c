/* gate: _utc_now
 * Wired harness: calls verify_utc_now (verification_evidence.c,
 * wrapper over the static ve_utc_now used by the ledger ports)
 * and renders the same format projection as the twin:
 * year|T-separator|dot-count|offset-suffix. Clock values cannot
 * match across calls; the ISO-8601 shape is the contract.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "verification_evidence.h"
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_utc_now");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char now[64];
        verify_utc_now(now, sizeof now);
        size_t nl = strlen(now);
        int dots = 0;
        for (size_t k = 0; k < nl; k++) if (now[k] == '.') dots++;
        char pack[64];
        snprintf(pack, sizeof(pack), "%.4s|%s|%d|%s",
                 now, (nl > 10 && now[10] == 'T') ? "True" : "False", dots,
                 (nl >= 6 && strcmp(now + nl - 6, "+00:00") == 0) ? "True" : "False");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_utc_now");
    }
    return 0;
}
