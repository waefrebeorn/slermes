/* gate: _blank_echo_indices_after */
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
        WCUP_BEGIN("_blank_echo_indices_after");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "blank_flags");
            long long user_idx = (long long)(json_obj_get(fx, "user_idx") && json_obj_get(fx, "user_idx")->type == JSON_NUMBER ? json_obj_get(fx, "user_idx")->num_val : 0.0);
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            if (user_idx >= 0) {
                long long idx = user_idx + 1;
                while (idx < n) {
                    int blank = 0;
                    if (flags && flags->type == JSON_ARRAY && (size_t)idx < flags->c.count) {
                        json_t *fv = flags->c.items[idx];
                        blank = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    if (!blank) break;
                    idx++;
                }
                int emit = idx != user_idx + 1 && idx < n;
                if (emit) {
                    json_t *m = msgs->c.items[idx];
                    json_t *role = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "role") : NULL;
                    emit = role && role->type == JSON_STRING && strcmp(role->str_val, "assistant") == 0;
                }
                if (emit) {
                    for (long long i = user_idx + 1; i < idx; i++) {
                        if (i > user_idx + 1) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        char nb[32];
                        snprintf(nb, sizeof(nb), "%lld", i);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_blank_echo_indices_after");
    }
    return 0;
}
