/* gate: _current_cron_store core -- {"override":..|null,"constants":..,"snapshot":..,"home":..,"hermes_dir":..} pack resolved */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_current_cron_store_core(const char *override_dir,
                                              const char *constants_dir,
                                              const char *snapshot_dir,
                                              const char *home_dir,
                                              const char *hermes_dir);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_current_cron_store");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *r = cronjobs_current_cron_store_core(
            jstrv(fx, "override"), jstrv(fx, "constants"), jstrv(fx, "snapshot"),
            jstrv(fx, "home"), jstrv(fx, "hermes_dir"));
        WCUP_VALSTR(r ? r : "null");
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_current_cron_store");
    }
    return 0;
}
