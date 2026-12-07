/* gate: _auth_refresh_provider_for_route -- {"resolved":..,"base":..} pack provider */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *aux__auth_refresh_provider_for_route(const char *resolved_provider,
                                                  const char *client_base_url);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_auth_refresh_provider_for_route");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = aux__auth_refresh_provider_for_route(jstrv(fx, "resolved"), jstrv(fx, "base"));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_auth_refresh_provider_for_route");
    }
    return 0;
}
