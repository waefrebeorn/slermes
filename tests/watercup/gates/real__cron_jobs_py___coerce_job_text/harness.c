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
        const char *bar = strchr(fix, '|');
        char vbuf[8192];
        size_t vn = bar ? (size_t)(bar - fix) : strlen(fix);
        if (vn >= sizeof(vbuf)) vn = sizeof(vbuf) - 1;
        memcpy(vbuf, fix, vn);
        vbuf[vn] = '\0';
        char *err = NULL;
        json_t *v = json_parse(vbuf, &err);
        char *r = (v || strstr(vbuf, "null")) ? cronjobs_coerce_job_text(v, bar ? bar + 1 : "") : NULL;
        WCUP_VALSTR(r ? r : "NULL");
        free(r);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_job_text");
    }
    return 0;
}
