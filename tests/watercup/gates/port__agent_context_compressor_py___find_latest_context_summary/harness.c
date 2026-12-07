/* gate: _find_latest_context_summary */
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
        WCUP_BEGIN("_find_latest_context_summary");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *sums = json_obj_get(fx, "summaries");
            json_t *last = NULL;
            if (sums && sums->type == JSON_ARRAY && sums->c.count > 0) last = sums->c.items[sums->c.count - 1];
            if (!last || last->type != JSON_ARRAY || last->c.count < 2) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                json_t *iv = last->c.items[0];
                json_t *tv = last->c.items[1];
                snprintf(pack, sizeof(pack), "%lld|%s", (long long)(iv && iv->type == JSON_NUMBER ? iv->num_val : 0), (tv && tv->type == JSON_STRING) ? tv->str_val : "");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_latest_context_summary");
    }
    return 0;
}
