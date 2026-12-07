/* gate: _find_context_summaries */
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
        WCUP_BEGIN("_find_context_summaries");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "summary_flags");
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            long long start = (long long)(json_obj_get(fx, "start") && json_obj_get(fx, "start")->type == JSON_NUMBER ? json_obj_get(fx, "start")->num_val : 0.0);
            long long end = (long long)(json_obj_get(fx, "end") && json_obj_get(fx, "end")->type == JSON_NUMBER ? json_obj_get(fx, "end")->num_val : 0.0);
            if (start < 0) start = 0;
            if (start > n) start = n;
            if (end < start) end = start;
            if (end > n) end = n;
            for (long long i = start; i < end; i++) {
                int is_sum = 0;
                if (flags && flags->type == JSON_ARRAY && (size_t)i < flags->c.count) {
                    json_t *fv = flags->c.items[i];
                    is_sum = fv && fv->type == JSON_BOOL && fv->bool_val;
                }
                if (!is_sum) continue;
                json_t *m = msgs->c.items[i];
                json_t *cv = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "content") : NULL;
                const char *text = (cv && cv->type == JSON_STRING) ? cv->str_val : "";
                if (*pack) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                char nb[32];
                snprintf(nb, sizeof(nb), "%lld:", i);
                strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                strncat(pack, text, sizeof(pack) - strlen(pack) - 1);
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_context_summaries");
    }
    return 0;
}
