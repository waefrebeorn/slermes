/* gate: _normalize_job_optional_text core -- {"v":..,"strip":0/1} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_normalize_job_optional_text_core(const json_t *v, int strip_trailing_slash);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_job_optional_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *v = fx ? json_obj_get(fx, "v") : NULL;
        json_t *sv = fx ? json_obj_get(fx, "strip") : NULL;
        char *r = cronjobs_normalize_job_optional_text_core(v,
            (sv && sv->type == JSON_BOOL && sv->bool_val) ? 1 : 0);
        WCUP_VALSTR(r ? r : "none");
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_job_optional_text");
    }
    return 0;
}
