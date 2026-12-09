/* gate: strip_cache_points
 * Wired harness: calls strip_cache_points (bedrock_adapter_gaps.c,
 * ccflow-style {kwargs,placement} in -> {same,value} out) with
 * io=NULL (the strip path never reaches a seam). Renders the
 * twin identity projection same/changed. The previous harness
 * echoed the fixture expected field. ba_io_t mirrored verbatim
 * from bedrock_adapter_gaps.c (no header declares it).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

typedef struct ba_io {
    json_t *(*call)(struct ba_io *io, const char *name, json_t *args);
    json_t *trace;
    void *ctx;
} ba_io_t;

extern json_t *strip_cache_points(ba_io_t *io, json_t *in);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("strip_cache_points");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        /* Mirror the twin default: absent/non-object kwargs -> {}
         * (the C port raises on a missing kwargs object). */
        json_t *in = fx;
        json_t *owned = NULL;
        json_t *kw = fx ? json_obj_get(fx, "kwargs") : NULL;
        if (!kw || kw->type != JSON_OBJECT) {
            owned = json_object();
            json_set(owned, "kwargs", json_object());
            json_t *pv = fx ? json_obj_get(fx, "placement") : NULL;
            const char *pl = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ? pv->str_val : "tools";
            json_set(owned, "placement", json_string(pl));
            in = owned;
        }
        json_t *out = in ? strip_cache_points(NULL, in) : NULL;
        json_t *samev = out ? json_obj_get(out, "same") : NULL;
        WCUP_VALSTR((samev && samev->type == JSON_BOOL && samev->bool_val) ? "same" : "changed");
        if (out) json_free(out);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("strip_cache_points");
    }
    return 0;
}
