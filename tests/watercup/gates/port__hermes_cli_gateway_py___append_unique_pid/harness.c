/* gate: _append_unique_pid */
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
        WCUP_BEGIN("_append_unique_pid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *pids = json_obj_get(fx, "pids");
            json_t *excl = json_obj_get(fx, "exclude");
            long long pid = (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0);
            long long self_pid = (long long)(json_obj_get(fx, "self_pid") && json_obj_get(fx, "self_pid")->type == JSON_NUMBER ? json_obj_get(fx, "self_pid")->num_val : 0.0);
            int present = (json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type != JSON_NULL);
            char joined[512] = "";
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count; i++) {
                    json_t *iv = pids->c.items[i];
                    if (!iv || iv->type != JSON_NUMBER) continue;
                    if (*joined) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    char seg[32];
                    snprintf(seg, sizeof(seg), "%lld", (long long)iv->num_val);
                    strncat(joined, seg, sizeof(joined) - strlen(joined) - 1);
                }
            int excluded = 0;
            if (excl && excl->type == JSON_ARRAY)
                for (size_t i = 0; i < excl->c.count; i++) {
                    json_t *iv = excl->c.items[i];
                    if (iv && iv->type == JSON_NUMBER && (long long)iv->num_val == pid) excluded = 1;
                }
            int already = 0;
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count; i++) {
                    json_t *iv = pids->c.items[i];
                    if (iv && iv->type == JSON_NUMBER && (long long)iv->num_val == pid) already = 1;
                }
            if (present && pid > 0 && pid != self_pid && !excluded && !already) {
                if (*joined) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                char seg[32];
                snprintf(seg, sizeof(seg), "%lld", pid);
                strncat(joined, seg, sizeof(joined) - strlen(joined) - 1);
            }
            snprintf(pack, sizeof(pack), "%s", joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_append_unique_pid");
    }
    return 0;
}
