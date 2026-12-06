/* gate: _claim_is_live -- fixtures "CLAIM|NOW|TTL" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_claim_is_live(const json_t *claim, time_t now, double ttl_seconds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_claim_is_live");
        const char *fix = argv[i];
        const char *b1 = strrchr(fix, '|');
        const char *b2 = b1 ? memchr(fix, '|', (size_t)(b1 - fix)) : NULL;
        /* CLAIM may contain '|'? no. split on last two */
        char pack[16];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *err = NULL;
            char *claim_s = strndup(fix, (size_t)(b2 - fix));
            json_t *claim = json_parse(claim_s, &err);
            time_t now = (time_t)strtoll(b2 + 1, NULL, 10);
            double ttl = strtod(b1 + 1, NULL);
            snprintf(pack, sizeof(pack), "%d", cronjobs_claim_is_live(claim, now, ttl) ? 1 : 0);
            free(claim_s);
            if (claim) json_free(claim);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_claim_is_live");
    }
    return 0;
}
