/* gate: _log_skip_unhealthy core -- sequence fixtures; pack logged flags */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int auxc_log_skip_unhealthy_core(const char *label, const char *task,
                                        double now_epoch, double *out_logged_at);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_log_skip_unhealthy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *seq = fx ? json_obj_get(fx, "seq") : NULL;
        char pack[256];
        pack[0] = '\0';
        if (seq && seq->type == JSON_ARRAY) {
            for (size_t k = 0; k < seq->c.count; k++) {
                json_t *step = seq->c.items[k];
                json_t *lv = step ? json_obj_get(step, "label") : NULL;
                json_t *nv = step ? json_obj_get(step, "now") : NULL;
                double logged_at = 0;
                int r = auxc_log_skip_unhealthy_core(
                    lv && lv->type == JSON_STRING ? lv->str_val : "",
                    "vision",
                    nv && nv->type == JSON_NUMBER ? nv->num_val : 0.0,
                    &logged_at);
                char piece[64];
                snprintf(piece, sizeof(piece), "%s%d", k ? "," : "", r ? 1 : 0);
                strncat(pack, piece, sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_log_skip_unhealthy");
    }
    return 0;
}
