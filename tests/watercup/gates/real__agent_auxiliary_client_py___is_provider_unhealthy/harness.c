/* gate: _is_provider_unhealthy -- {"label":..,"ttl":secs} preseed via mark, pack is */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int auxc_mark_provider_unhealthy(const char *label, long ttl_seconds);
extern bool auxc_is_provider_unhealthy(const char *label);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_provider_unhealthy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *lv = fx ? json_obj_get(fx, "label") : NULL;
        json_t *tv = fx ? json_obj_get(fx, "ttl") : NULL;
        const char *label = lv && lv->type == JSON_STRING ? lv->str_val : "";
        long ttl = tv && tv->type == JSON_NUMBER ? (long)tv->num_val : 2100;
        if (tv && tv->type == JSON_NUMBER) auxc_mark_provider_unhealthy(label, ttl);
        int r = auxc_is_provider_unhealthy(label) ? 1 : 0;
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_provider_unhealthy");
    }
    return 0;
}
