/* gate: _normalize_reasoning_effort -- pack level / "none" / "raise" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_normalize_reasoning_effort(const char *value, char **err);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_reasoning_effort");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        char numbuf[64];
        const char *s = NULL;
        if (v && v->type == JSON_STRING) s = v->str_val;
        else if (v && v->type == JSON_NUMBER) { snprintf(numbuf, sizeof(numbuf), "%g", v->num_val); s = numbuf; }
        else if (v && v->type == JSON_BOOL) { s = v->bool_val ? "True" : "False"; }
        char *e2 = NULL;
        char *r = NULL;
        if (v && v->type == JSON_NULL) r = NULL;
        else if (s) r = cronjobs_normalize_reasoning_effort(s, &e2);
        char pack[512];
        if (!v || v->type == JSON_NULL) snprintf(pack, sizeof(pack), "none");
        else if (e2) snprintf(pack, sizeof(pack), "raise");
        else snprintf(pack, sizeof(pack), "%s", r ? r : "none");
        WCUP_VALSTR(pack);
        free(r); free(e2);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_reasoning_effort");
    }
    return 0;
}
