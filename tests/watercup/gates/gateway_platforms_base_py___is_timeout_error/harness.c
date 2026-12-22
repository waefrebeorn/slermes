/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool gwb_is_timeout_error(const char *error);
static void run_one(const char *arg) {
    WCUP_BEGIN("gwb_is_timeout_error");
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
    bool r = gwb_is_timeout_error(val);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("gwb_is_timeout_error");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
