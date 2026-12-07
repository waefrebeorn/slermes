/* gate: _message_timestamps_enabled */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool gw_message_timestamps_enabled(const char *user_config_json);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_message_timestamps_enabled");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cfg = fx ? json_obj_get(fx, "cfg") : NULL;
        char *cj = cfg ? json_dumps_default(cfg) : NULL;
        int r = gw_message_timestamps_enabled(cj);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        free(cj);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_message_timestamps_enabled");
    }
    return 0;
}
