/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *gateway_authz_mixin_auth_env(const char *name, const char *dflt);
static void run_one(const char *arg) {
    WCUP_BEGIN("gateway_authz_mixin_auth_env");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *nv = fx ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
    const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
    const char *dflt = (dv && dv->type == JSON_STRING) ? dv->str_val : "";
    const json_t *ev = fx ? json_obj_get(fx, "env") : NULL;
    if (name) {
        if (ev && ev->type == JSON_STRING) setenv(name, ev->str_val ? ev->str_val : "", 1);
        else unsetenv(name);
    }
    char *r = gateway_authz_mixin_auth_env(name, dflt);
    WCUP_VALSTR(r ? r : "");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("gateway_authz_mixin_auth_env");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
