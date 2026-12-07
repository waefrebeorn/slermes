/* gate: record_start_and_check_storm */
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
        WCUP_BEGIN("record_start_and_check_storm");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *entries = json_obj_get(fx, "entries");
            double now = (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            double window = (json_obj_get(fx, "window_s") && json_obj_get(fx, "window_s")->type == JSON_NUMBER ? json_obj_get(fx, "window_s")->num_val : 0.0);
            long long max_starts = (long long)(json_obj_get(fx, "max_starts") && json_obj_get(fx, "max_starts")->type == JSON_NUMBER ? json_obj_get(fx, "max_starts")->num_val : 0.0);
            long long recent = 1;
            if (entries && entries->type == JSON_ARRAY)
                for (size_t i = 0; i < entries->c.count; i++) {
                    json_t *ev = entries->c.items[i];
                    if (!ev || ev->type != JSON_NUMBER) continue;
                    if (ev->num_val > now - window) recent++;
                }
            snprintf(pack, sizeof(pack), "%d|%lld", recent > max_starts ? 1 : 0, recent);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("record_start_and_check_storm");
    }
    return 0;
}
