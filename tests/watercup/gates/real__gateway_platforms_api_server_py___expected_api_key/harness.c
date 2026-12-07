/* gate: _expected_api_key */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_expected_key_core(int profile_default_or_absent, const char *self_key, const char *secret_val, int usable, int secret_raises, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_expected_api_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ek[2048];
        gw_apis_expected_key_core((json_obj_get(fx, "profile_default") && json_obj_get(fx, "profile_default")->type == JSON_BOOL && json_obj_get(fx, "profile_default")->bool_val ? 1 : 0), (json_obj_get(fx, "self_key") && json_obj_get(fx, "self_key")->type == JSON_STRING ? json_obj_get(fx, "self_key")->str_val : NULL), (json_obj_get(fx, "secret_val") && json_obj_get(fx, "secret_val")->type == JSON_STRING ? json_obj_get(fx, "secret_val")->str_val : NULL), (json_obj_get(fx, "usable") && json_obj_get(fx, "usable")->type == JSON_BOOL && json_obj_get(fx, "usable")->bool_val ? 1 : 0), (json_obj_get(fx, "secret_raises") && json_obj_get(fx, "secret_raises")->type == JSON_BOOL && json_obj_get(fx, "secret_raises")->bool_val ? 1 : 0), ek, sizeof(ek));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", ek);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_expected_api_key");
    }
    return 0;
}
