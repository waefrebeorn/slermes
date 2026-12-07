/* gate: resolve_proxy_url */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_resolve_proxy_core(int scoped_present, const char *scoped_val, const char *configured, int trust, const char *first_env, const char *macos_val, int bypass, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_proxy_url");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rp[4096];
        gw_resolve_proxy_core((json_obj_get(fx, "scoped_present") && json_obj_get(fx, "scoped_present")->type == JSON_BOOL && json_obj_get(fx, "scoped_present")->bool_val ? 1 : 0), (json_obj_get(fx, "scoped_val") && json_obj_get(fx, "scoped_val")->type == JSON_STRING ? json_obj_get(fx, "scoped_val")->str_val : NULL), (json_obj_get(fx, "configured") && json_obj_get(fx, "configured")->type == JSON_STRING ? json_obj_get(fx, "configured")->str_val : NULL), (json_obj_get(fx, "trust") && json_obj_get(fx, "trust")->type == JSON_BOOL && json_obj_get(fx, "trust")->bool_val ? 1 : 0), (json_obj_get(fx, "first_env") && json_obj_get(fx, "first_env")->type == JSON_STRING ? json_obj_get(fx, "first_env")->str_val : NULL), (json_obj_get(fx, "macos_val") && json_obj_get(fx, "macos_val")->type == JSON_STRING ? json_obj_get(fx, "macos_val")->str_val : NULL), (json_obj_get(fx, "bypass") && json_obj_get(fx, "bypass")->type == JSON_BOOL && json_obj_get(fx, "bypass")->bool_val ? 1 : 0), rp, sizeof(rp));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_proxy_url");
    }
    return 0;
}
