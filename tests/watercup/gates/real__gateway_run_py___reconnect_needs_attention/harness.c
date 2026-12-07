/* gate: _reconnect_needs_attention */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_reconnect_attention_core(double threshold, int has_queued, double queued_at, double now, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reconnect_needs_attention");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ra[256];
        json_t *qv = fx ? json_obj_get(fx, "queued_at") : NULL;
        gw_reconnect_attention_core((json_obj_get(fx, "threshold") && json_obj_get(fx, "threshold")->type == JSON_NUMBER ? json_obj_get(fx, "threshold")->num_val : 0.0),
            qv && qv->type == JSON_NUMBER ? 1 : 0,
            qv && qv->type == JSON_NUMBER ? qv->num_val : 0.0,
            (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0), ra, sizeof(ra));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", ra);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reconnect_needs_attention");
    }
    return 0;
}
