/* gate: _reappend_inflight_user_task */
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
        WCUP_BEGIN("_reappend_inflight_user_task");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *compressed = json_obj_get(fx, "compressed");
            json_t *inflight = json_obj_get(fx, "inflight");
            int has_inflight = inflight && inflight->type == JSON_OBJECT;
            long long n = (compressed && compressed->type == JSON_ARRAY) ? (long long)compressed->c.count : 0;
            if (!has_inflight || n == 0) {
                /* unchanged */
            } else {
                /* append copy at end only when a carrier (is_summary) exists */
                int has_carrier = 0;
                if (compressed && compressed->type == JSON_ARRAY)
                    for (size_t ci = 0; ci < compressed->c.count; ci++) {
                        json_t *cm = compressed->c.items[ci];
                        json_t *sv = cm ? json_obj_get(cm, "is_summary") : NULL;
                        if (sv && sv->type == JSON_BOOL && sv->bool_val) has_carrier = 1;
                    }
                if (has_carrier) n += 1;
            }
            for (long long i = 0; i < n; i++) {
                json_t *m;
                if (has_inflight && n > 0 && i == n - 1 && compressed && compressed->type == JSON_ARRAY && (size_t)i >= compressed->c.count) m = inflight;
                else m = (compressed && compressed->type == JSON_ARRAY && (size_t)i < compressed->c.count) ? compressed->c.items[i] : NULL;
                if (!m) continue;
                json_t *cv = json_obj_get(m, "content");
                if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                if (cv && cv->type == JSON_STRING) {
                    if (m == inflight) strncat(pack, "[STILL IN PROGRESS \xe2\x80\x94 this is the active request, restated after the compaction boundary because it was not finished yet. Continue it; do not start over.]\n", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, cv->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reappend_inflight_user_task");
    }
    return 0;
}
