/* gate: _multimodal_validation_error */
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
        WCUP_BEGIN("_multimodal_validation_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *raw = (json_obj_get(fx, "exc_text") && json_obj_get(fx, "exc_text")->type == JSON_STRING ? json_obj_get(fx, "exc_text")->str_val : NULL) ? (json_obj_get(fx, "exc_text") && json_obj_get(fx, "exc_text")->type == JSON_STRING ? json_obj_get(fx, "exc_text")->str_val : NULL) : "";
            const char *colon = strchr(raw, ':');
            char code[256];
            const char *msg = raw;
            if (colon && colon[1] != '\0') {
                size_t cl = colon - raw;
                if (cl >= sizeof(code)) cl = sizeof(code) - 1;
                memcpy(code, raw, cl);
                code[cl] = '\0';
                msg = colon + 1;
            } else {
                snprintf(code, sizeof(code), "invalid_content_part");
            }
            snprintf(pack, sizeof(pack), "%s|400|%s|%s", msg, code, (json_obj_get(fx, "param") && json_obj_get(fx, "param")->type == JSON_STRING ? json_obj_get(fx, "param")->str_val : NULL) ? (json_obj_get(fx, "param") && json_obj_get(fx, "param")->type == JSON_STRING ? json_obj_get(fx, "param")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_multimodal_validation_error");
    }
    return 0;
}
