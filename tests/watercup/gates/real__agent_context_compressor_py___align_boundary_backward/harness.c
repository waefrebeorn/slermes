/* gate: _align_boundary_backward */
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
        WCUP_BEGIN("_align_boundary_backward");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msgs = json_obj_get(fx, "messages");
            long long idx = (long long)(json_obj_get(fx, "idx") && json_obj_get(fx, "idx")->type == JSON_NUMBER ? json_obj_get(fx, "idx")->num_val : 0.0);
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            long long result = idx;
            if (idx > 0 && idx < n) {
                long long check = -1;
                for (long long i = idx - 1; i >= 0; i--) {
                    json_t *m = msgs->c.items[i];
                    json_t *role = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "role") : NULL;
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "tool") != 0) { check = i; break; }
                }
                if (check >= 0) {
                    json_t *cm = msgs->c.items[check];
                    json_t *crole = json_obj_get(cm, "role");
                    json_t *ctc = json_obj_get(cm, "tool_calls");
                    if (crole && crole->type == JSON_STRING && strcmp(crole->str_val, "assistant") == 0 &&
                        ctc && ctc->type == JSON_ARRAY && ctc->c.count > 0) {
                        result = check;
                    }
                }
            }
            snprintf(pack, sizeof(pack), "%lld", result);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_align_boundary_backward");
    }
    return 0;
}
