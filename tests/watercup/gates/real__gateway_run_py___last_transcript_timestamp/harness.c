/* gate: _last_transcript_timestamp */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const json_t *gw_last_transcript_ts_core(const json_t *history);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_last_transcript_timestamp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *ts = gw_last_transcript_ts_core(json_obj_get(fx, "history"));
        char pack[512];
        if (!ts) {
            snprintf(pack, sizeof(pack), "none");
        } else if (ts->type == JSON_STRING) {
            snprintf(pack, sizeof(pack), "%s", ts->str_val ? ts->str_val : "");
        } else if (ts->type == JSON_NUMBER) {
            snprintf(pack, sizeof(pack), "%g", ts->num_val);
        } else if (ts->type == JSON_BOOL) {
            snprintf(pack, sizeof(pack), "%s", ts->bool_val ? "True" : "False");
        } else {
            snprintf(pack, sizeof(pack), "other");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_last_transcript_timestamp");
    }
    return 0;
}
