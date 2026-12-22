/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern int gw_base__is_animation_url(const char *url);
static void run_one(const char *arg) {
    WCUP_BEGIN("gw_base__is_animation_url");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
    char nbuf[128];
    const char *val = NULL;
    if (vv && vv->type == JSON_STRING) val = vv->str_val;
    else if (vv && vv->type == JSON_NUMBER) {
        if (vv->num_val == (double)(long long)vv->num_val)
            snprintf(nbuf, sizeof(nbuf), "%lld", (long long)vv->num_val);
        else
            snprintf(nbuf, sizeof(nbuf), "%.15g", vv->num_val);
        val = nbuf;
    }
    bool r = gw_base__is_animation_url(val) != 0;
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("gw_base__is_animation_url");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
