/* gate: _record_ineffective_compression_verdict */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_ineffective_compression_verdict");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long cur = (long long)(json_obj_get(fx, "current") && json_obj_get(fx, "current")->type == JSON_NUMBER ? json_obj_get(fx, "current")->num_val : 0.0);
            long long count = (long long)(json_obj_get(fx, "count") && json_obj_get(fx, "count")->type == JSON_NUMBER ? json_obj_get(fx, "count")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%lld|%d", count, count != cur);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_ineffective_compression_verdict");
    }
    return 0;
}
