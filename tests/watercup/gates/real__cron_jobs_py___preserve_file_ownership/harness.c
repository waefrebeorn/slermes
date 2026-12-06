/* gate: _preserve_file_ownership core -- fixtures {"has_before":0/1}; pack rc (Windows no-op) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_preserve_file_ownership_core(const char *path, int has_before);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("cron", 0755);
    { FILE *f = fopen("cron/jobs.json", "w"); if (f) { fputs("{}", f); fclose(f); } }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_preserve_file_ownership");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *hv = fx ? json_obj_get(fx, "has_before") : NULL;
        int rc = cronjobs_preserve_file_ownership_core("cron/jobs.json",
            (hv && hv->type == JSON_BOOL && hv->bool_val) ? 1 : 0);
        char pack[32];
        snprintf(pack, sizeof(pack), "%d", rc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_preserve_file_ownership");
    }
    return 0;
}
