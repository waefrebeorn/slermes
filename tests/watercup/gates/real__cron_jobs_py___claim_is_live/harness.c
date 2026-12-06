/* gate: _claim_is_live -- {"claim":..,"now":epoch,"ttl":secs} pack 1/0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_claim_is_live(const json_t *claim, time_t now, double ttl_seconds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_claim_is_live");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *claim = fx ? json_obj_get(fx, "claim") : NULL;
        json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        json_t *tv = fx ? json_obj_get(fx, "ttl") : NULL;
        time_t now = nv ? (time_t)nv->num_val : 0;
        double ttl = tv ? tv->num_val : 0.0;
        int r = cronjobs_claim_is_live(claim, now, ttl) ? 1 : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_claim_is_live");
    }
    return 0;
}
