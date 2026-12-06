/* gate: _peek_jobs_unlocked core -- fixtures DATA_JSON; pack dump or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_peek_jobs_unlocked_core(const json_t *data);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_peek_jobs_unlocked");
        char *err = NULL;
        json_t *data = json_parse(argv[i], &err);
        json_t *r = data ? cronjobs_peek_jobs_unlocked_core(data) : NULL;
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "none");
        free(dump);
        if (r) json_free(r);
        if (data) json_free(data);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_peek_jobs_unlocked");
    }
    return 0;
}
