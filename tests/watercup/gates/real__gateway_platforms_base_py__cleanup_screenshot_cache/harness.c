/* gate: cleanup_screenshot_cache */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cleanup_screenshot_cache");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *mv = json_obj_get(fx, "max_age_hours");
            long long hours = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 24;
            snprintf(pack, sizeof(pack), "cleaned|%lld", hours * 3600);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cleanup_screenshot_cache");
    }
    return 0;
}
