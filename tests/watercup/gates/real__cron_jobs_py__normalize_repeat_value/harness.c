/* gate: normalize_repeat_value core -- fixtures VALUE_JSON; pack int/none/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_normalize_repeat_value_core(const json_t *v, long long *out_val);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_repeat_value");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        long long out = 0;
        int rc = v ? cronjobs_normalize_repeat_value_core(v, &out) : -1;
        char pack[128];
        if (rc > 0) snprintf(pack, sizeof(pack), "%lld", out);
        else if (rc == 0) snprintf(pack, sizeof(pack), "none");
        else snprintf(pack, sizeof(pack), "raise");
        WCUP_VALSTR(pack);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("normalize_repeat_value");
    }
    return 0;
}
