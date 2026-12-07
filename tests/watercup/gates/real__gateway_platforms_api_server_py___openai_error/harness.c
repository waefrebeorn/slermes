/* gate: _openai_error */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_openai_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s|%s|%s|%s", (json_obj_get(fx, "redacted_message") && json_obj_get(fx, "redacted_message")->type == JSON_STRING ? json_obj_get(fx, "redacted_message")->str_val : NULL) ? (json_obj_get(fx, "redacted_message") && json_obj_get(fx, "redacted_message")->type == JSON_STRING ? json_obj_get(fx, "redacted_message")->str_val : NULL) : "", (json_obj_get(fx, "err_type") && json_obj_get(fx, "err_type")->type == JSON_STRING ? json_obj_get(fx, "err_type")->str_val : NULL) ? (json_obj_get(fx, "err_type") && json_obj_get(fx, "err_type")->type == JSON_STRING ? json_obj_get(fx, "err_type")->str_val : NULL) : "invalid_request_error", (json_obj_get(fx, "param") && json_obj_get(fx, "param")->type == JSON_STRING ? json_obj_get(fx, "param")->str_val : NULL) ? (json_obj_get(fx, "param") && json_obj_get(fx, "param")->type == JSON_STRING ? json_obj_get(fx, "param")->str_val : NULL) : "none", (json_obj_get(fx, "code") && json_obj_get(fx, "code")->type == JSON_STRING ? json_obj_get(fx, "code")->str_val : NULL) ? (json_obj_get(fx, "code") && json_obj_get(fx, "code")->type == JSON_STRING ? json_obj_get(fx, "code")->str_val : NULL) : "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_openai_error");
    }
    return 0;
}
