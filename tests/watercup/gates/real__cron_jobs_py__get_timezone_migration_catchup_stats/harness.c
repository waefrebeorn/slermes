/* gate: get_timezone_migration_catchup_stats core -- fixture STATE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_timezone_migration_catchup_stats_core(const json_t *state);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_timezone_migration_catchup_stats");
        char *err = NULL;
        json_t *state = json_parse(argv[i], &err);
        json_t *r = cronjobs_timezone_migration_catchup_stats_core(state);
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "null");
        free(dump);
        if (r) json_free(r);
        if (state) json_free(state);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_timezone_migration_catchup_stats");
    }
    return 0;
}
