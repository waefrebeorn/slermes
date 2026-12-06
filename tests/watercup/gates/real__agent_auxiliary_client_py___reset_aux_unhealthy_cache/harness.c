/* gate: _reset_aux_unhealthy_cache -- mark then reset then is; pack is-after */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int auxc_mark_provider_unhealthy(const char *label, long ttl_seconds);
extern bool auxc_is_provider_unhealthy(const char *label);
extern int auxc_reset_aux_unhealthy_cache(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reset_aux_unhealthy_cache");
        auxc_mark_provider_unhealthy("openai", 3600);
        auxc_reset_aux_unhealthy_cache();
        int r = auxc_is_provider_unhealthy("openai") ? 1 : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reset_aux_unhealthy_cache");
    }
    return 0;
}
