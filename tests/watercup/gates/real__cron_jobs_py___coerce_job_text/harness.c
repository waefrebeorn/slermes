/* gate: _coerce_job_text -- fixtures "VALUE_JSON|FALLBACK" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_coerce_job_text(const json_t *value, const char *fallback);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_job_text");
        const char *fix = argv[i];
        const char *bar = strrchr(fix, '|');
        char *err = NULL;
        json_t *v = NULL;
        char *vs = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        if (strcmp(vs, "null") == 0) v = json_parse("null", &err);
        else v = json_parse(vs, &err);
        char *r = cronjobs_coerce_job_text(v, bar ? bar + 1 : "");
        WCUP_VALSTR(r ? r : "NULL");
        free(r); free(vs);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_job_text");
    }
    return 0;
}
