/* gate: _record_hygiene_cooldown */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_record_cooldown_core(int has_store, int raises, const char *session_id, double now, double cooldown, int has_error, const char *error, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_hygiene_cooldown");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rc[1024];
        json_t *ev = fx ? json_obj_get(fx, "error") : NULL;
        gw_record_cooldown_core(
            json_obj_get(fx, "has_store") && json_obj_get(fx, "has_store")->type == JSON_BOOL && json_obj_get(fx, "has_store")->bool_val ? 1 : 0,
            json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0,
            json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : "",
            json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0,
            json_obj_get(fx, "cooldown") && json_obj_get(fx, "cooldown")->type == JSON_NUMBER ? json_obj_get(fx, "cooldown")->num_val : 0.0,
            ev && ev->type == JSON_STRING ? 1 : 0,
            ev && ev->type == JSON_STRING ? ev->str_val : NULL,
            rc, sizeof(rc));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_hygiene_cooldown");
    }
    return 0;
}
