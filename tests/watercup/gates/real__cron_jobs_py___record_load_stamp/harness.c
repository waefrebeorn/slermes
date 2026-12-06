/* gate: _record_load_stamp core -- fixtures "DEPTH|STAMP_JSON" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_record_load_stamp_core(json_t *state, const json_t *stamp_json);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_load_stamp");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *state = json_object();
        json_set(state, "depth", json_number(bar ? atof(fix) : 0));
        json_set(state, "load_stamp", json_string("ORIGINAL"));
        json_t *stamp = bar ? json_parse(bar + 1, &err) : NULL;
        cronjobs_record_load_stamp_core(state, stamp);
        char *dump = json_dumps_default(state);
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        json_free(state);
        if (stamp) json_free(stamp);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_load_stamp");
    }
    return 0;
}
