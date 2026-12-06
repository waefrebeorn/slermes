/* gate: load_jobs core -- fixtures DATA_JSON; pack dump or "raise:<kind>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_parse_jobs_file_core(const char *contents, bool *used_fallback, const char **err_kind);
extern json_t *cronjobs_load_jobs_core(const json_t *data, int *out_repair);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("load_jobs");
        bool fb = false;
        const char *kind = NULL;
        json_t *data = cronjobs_parse_jobs_file_core(argv[i], &fb, &kind);
        char pack[16384];
        if (!data) {
            snprintf(pack, sizeof(pack), "raise:%s", kind ? kind : "parse");
        } else {
            int repair = 0;
            json_t *jobs = cronjobs_load_jobs_core(data, &repair);
            if (!jobs) {
                snprintf(pack, sizeof(pack), "raise:corrupt");
            } else {
                char *dump = json_dumps_default(jobs);
                snprintf(pack, sizeof(pack), "%s", dump ? dump : "null");
                free(dump);
                json_free(jobs);
            }
            json_free(data);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("load_jobs");
    }
    return 0;
}
