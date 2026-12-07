/* gate: _wrap_current_message_with_observed_context */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_wrap_observed_core(const json_t *message, const char *observed);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_wrap_current_message_with_observed_context");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_wrap_observed_core(json_obj_get(fx, "message"), (json_obj_get(fx, "observed") && json_obj_get(fx, "observed")->type == JSON_STRING ? json_obj_get(fx, "observed")->str_val : NULL));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wrap_current_message_with_observed_context");
    }
    return 0;
}
