/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool pb_should_bypass_proxy_json(const json_t *fx);
extern bool pb_is_host_excluded_by_no_proxy_json(const char *hostname, const char *no_proxy_value);
static void run_one(const char *arg) {
    WCUP_BEGIN("pb_should_bypass_proxy_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    /* env arm: materialize fixture env vars (unset -> removed) */
    const char *keys[2] = {"NO_PROXY", "no_proxy"};
    for (int i = 0; i < 2; i++) {
        const json_t *ev = fx ? json_obj_get(fx, keys[i]) : NULL;
        if (ev && ev->type == JSON_STRING) setenv(keys[i], ev->str_val ? ev->str_val : "", 1);
        else unsetenv(keys[i]);
    }
    bool r;
    const json_t *hv = fx ? json_obj_get(fx, "hostname") : NULL;
    if (hv && hv->type == JSON_STRING) {
        const json_t *npv = json_obj_get(fx, "no_proxy");
        const char *np = (npv && npv->type == JSON_STRING) ? npv->str_val : NULL;
        r = pb_is_host_excluded_by_no_proxy_json(hv->str_val, np);
    } else {
        r = pb_should_bypass_proxy_json(fx);
    }
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("pb_should_bypass_proxy_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
