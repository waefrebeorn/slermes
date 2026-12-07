/* gate: _find_last_user_message_idx */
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
        WCUP_BEGIN("_find_last_user_message_idx");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "real_flags");
            long long head_end = (long long)(json_obj_get(fx, "head_end") && json_obj_get(fx, "head_end")->type == JSON_NUMBER ? json_obj_get(fx, "head_end")->num_val : 0.0);
            long long found = -1;
            if (msgs && msgs->type == JSON_ARRAY)
                for (long long i = (long long)msgs->c.count - 1; i >= head_end && i >= 0; i--) {
                    int real = 0;
                    if (flags && flags->type == JSON_ARRAY && (size_t)i < flags->c.count) {
                        json_t *fv = flags->c.items[i];
                        real = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    if (real) { found = i; break; }
                }
            snprintf(pack, sizeof(pack), "%lld", found);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_last_user_message_idx");
    }
    return 0;
}
