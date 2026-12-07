/* gate: _format_gateway_pids */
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
        WCUP_BEGIN("_format_gateway_pids");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *pids = json_obj_get(fx, "pids");
            json_t *lv = json_obj_get(fx, "limit");
            long long limit = (lv && lv->type != JSON_NULL) ? (long long)lv->num_val : 3;
            int has_limit = !(lv && lv->type == JSON_NULL);
            long long total = (pids && pids->type == JSON_ARRAY) ? (long long)pids->c.count : 0;
            long long take = total;
            if (has_limit && total > limit) take = limit;
            char joined[512] = "";
            if (pids && pids->type == JSON_ARRAY)
                for (long long i = 0; i < take; i++) {
                    json_t *iv = pids->c.items[i];
                    if (!iv || iv->type != JSON_NUMBER || iv->num_val <= 0) continue;
                    if (*joined) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
                    char seg[32];
                    snprintf(seg, sizeof(seg), "%lld", (long long)iv->num_val);
                    strncat(joined, seg, sizeof(joined) - strlen(joined) - 1);
                }
            if (has_limit && total > limit) {
                if (*joined) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, "...", sizeof(joined) - strlen(joined) - 1);
            }
            snprintf(pack, sizeof(pack), "%s", joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_gateway_pids");
    }
    return 0;
}
