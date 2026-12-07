/* gate: classify_send_error */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_error_blob_core(const char *error_text, const char *exc_str, const char *exc_class);
extern const char *gw_classify_send_error_core(const char *blob);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("classify_send_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *blob = gw_error_blob_core((json_obj_get(fx, "error_text") && json_obj_get(fx, "error_text")->type == JSON_STRING ? json_obj_get(fx, "error_text")->str_val : NULL), (json_obj_get(fx, "exc_str") && json_obj_get(fx, "exc_str")->type == JSON_STRING ? json_obj_get(fx, "exc_str")->str_val : NULL), (json_obj_get(fx, "exc_class") && json_obj_get(fx, "exc_class")->type == JSON_STRING ? json_obj_get(fx, "exc_class")->str_val : NULL));
        const char *rr = gw_classify_send_error_core(blob);
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr);
        free(blob);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("classify_send_error");
    }
    return 0;
}
