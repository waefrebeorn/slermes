/* gate: _reconnect_backoff */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_reconnect_backoff_core(long long attempt, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reconnect_backoff");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char bk[64];
        json_t *av = fx ? json_obj_get(fx, "attempt") : NULL;
        gw_reconnect_backoff_core(av && av->type == JSON_NUMBER ? (long long)av->num_val : 0, bk, sizeof(bk));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", bk);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reconnect_backoff");
    }
    return 0;
}
