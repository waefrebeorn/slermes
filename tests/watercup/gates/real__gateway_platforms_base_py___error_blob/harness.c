/* gate: _error_blob */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_error_blob_core(const char *error_text, const char *exc_str, const char *exc_class);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_error_blob");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_error_blob_core((json_obj_get(fx, "error_text") && json_obj_get(fx, "error_text")->type == JSON_STRING ? json_obj_get(fx, "error_text")->str_val : NULL), (json_obj_get(fx, "exc_str") && json_obj_get(fx, "exc_str")->type == JSON_STRING ? json_obj_get(fx, "exc_str")->str_val : NULL), (json_obj_get(fx, "exc_class") && json_obj_get(fx, "exc_class")->type == JSON_STRING ? json_obj_get(fx, "exc_class")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_error_blob");
    }
    return 0;
}
