/* gate: _handle_create_session */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_runtime_core(const char *value, int is_null, int has_nul, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_handle_create_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *body = json_obj_get(fx, "body");
            const char *raw_id = NULL;
            if (body && body->type == JSON_OBJECT) {
                json_t *v = json_obj_get(body, "id");
                if (!v || v->type == JSON_NULL) v = json_obj_get(body, "session_id");
                if (v && v->type == JSON_STRING) raw_id = v->str_val;
            }
            char cleaned[512];
            gw_apis_clean_runtime_core(raw_id, raw_id == NULL, 0, 1000000000LL, cleaned, sizeof(cleaned));
            const char *cr = (json_obj_get(fx, "create_raises") && json_obj_get(fx, "create_raises")->type == JSON_STRING) ? json_obj_get(fx, "create_raises")->str_val : NULL;
            const char *cmodel = (json_obj_get(fx, "created_model") && json_obj_get(fx, "created_model")->type == JSON_STRING) ? json_obj_get(fx, "created_model")->str_val : NULL;
            const char *cid = (json_obj_get(fx, "created_id") && json_obj_get(fx, "created_id")->type == JSON_STRING) ? json_obj_get(fx, "created_id")->str_val : NULL;
            int has_ctrl = (json_obj_get(fx, "has_ctrl") && json_obj_get(fx, "has_ctrl")->type == JSON_BOOL && json_obj_get(fx, "has_ctrl")->bool_val) ? 1 : 0;
            int unsafe = (json_obj_get(fx, "unsafe") && json_obj_get(fx, "unsafe")->type == JSON_BOOL && json_obj_get(fx, "unsafe")->bool_val) ? 1 : 0;
            int sysbad = (json_obj_get(fx, "sysprompt_bad") && json_obj_get(fx, "sysprompt_bad")->type == JSON_BOOL && json_obj_get(fx, "sysprompt_bad")->bool_val) ? 1 : 0;
            int lockerr = (json_obj_get(fx, "lock_err") && json_obj_get(fx, "lock_err")->type == JSON_BOOL && json_obj_get(fx, "lock_err")->bool_val) ? 1 : 0;
            if (cr && strcmp(cr, "exists") == 0) {
                snprintf(pack, sizeof(pack), "ERR:session_exists:409");
            } else if (!*cleaned) {
                snprintf(pack, sizeof(pack), "%s|%s|201", cid ? cid : "GEN", cmodel ? cmodel : "none");
            } else if (has_ctrl || unsafe) {
                snprintf(pack, sizeof(pack), "ERR:invalid_session_id:400");
            } else if (strlen(cleaned) > 256) {
                snprintf(pack, sizeof(pack), "ERR:invalid_session_id:400");
            } else if (sysbad) {
                snprintf(pack, sizeof(pack), "ERR:invalid_system_prompt:400");
            } else if (lockerr) {
                snprintf(pack, sizeof(pack), "LOCKERR");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|201", cleaned, cmodel ? cmodel : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_create_session");
    }
    return 0;
}
