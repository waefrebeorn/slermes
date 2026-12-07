/* gate: _read_nous_auth */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_read_nous_auth_core(int pool_present, const json_t *entry, const char *auth_file_content);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_nous_auth");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_read_nous_auth_core(json_obj_get(fx, "pool") && json_obj_get(fx, "pool")->type == JSON_BOOL && json_obj_get(fx, "pool")->bool_val ? 1 : 0, json_obj_get(fx, "entry"), (json_obj_get(fx, "auth_file") && json_obj_get(fx, "auth_file")->type == JSON_STRING ? json_obj_get(fx, "auth_file")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_nous_auth");
    }
    return 0;
}
