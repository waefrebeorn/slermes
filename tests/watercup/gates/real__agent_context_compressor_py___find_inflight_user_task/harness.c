/* gate: _find_inflight_user_task */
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
        WCUP_BEGIN("_find_inflight_user_task");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *act = json_obj_get(fx, "actionable_flags");
            json_t *realf = json_obj_get(fx, "real_flags");
            json_t *merged = json_obj_get(fx, "merged_flags");
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            long long last_user = -1;
            for (long long i = n - 1; i >= 0; i--) {
                json_t *m = msgs->c.items[i];
                if (!m || m->type != JSON_OBJECT) continue;
                json_t *role = json_obj_get(m, "role");
                int is_user = role && role->type == JSON_STRING && strcmp(role->str_val, "user") == 0;
                int actionable = act && act->type == JSON_ARRAY && (size_t)i < act->c.count && act->c.items[i] && act->c.items[i]->type == JSON_BOOL && act->c.items[i]->bool_val;
                int real = realf && realf->type == JSON_ARRAY && (size_t)i < realf->c.count && realf->c.items[i] && realf->c.items[i]->type == JSON_BOOL && realf->c.items[i]->bool_val;
                int merg = merged && merged->type == JSON_ARRAY && (size_t)i < merged->c.count && merged->c.items[i] && merged->c.items[i]->type == JSON_BOOL && merged->c.items[i]->bool_val;
                if ((is_user && actionable && real) || merg) { last_user = i; break; }
            }
            if (last_user < 0) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                int complete = 0;
                for (long long j = n - 1; j > last_user && !complete; j--) {
                    json_t *m = msgs->c.items[j];
                    if (!m || m->type != JSON_OBJECT) break;
                    json_t *role = json_obj_get(m, "role");
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) break;
                    json_t *tc = json_obj_get(m, "tool_calls");
                    if (tc && tc->type == JSON_ARRAY && tc->c.count > 0) break;
                    json_t *cv = json_obj_get(m, "content");
                    int textbearing = 0;
                    if (cv && cv->type == JSON_STRING && *cv->str_val) {
                        const char *s = cv->str_val;
                        while (*s && isspace((unsigned char)*s)) s++;
                        textbearing = *s != '\0';
                    }
                    if (textbearing) complete = 1;
                }
                if (complete) {
                    snprintf(pack, sizeof(pack), "none");
                } else {
                    json_t *um = msgs->c.items[last_user];
                    json_t *cv = json_obj_get(um, "content");
                    if (cv && cv->type == JSON_STRING) snprintf(pack, sizeof(pack), "%s", cv->str_val);
                    else snprintf(pack, sizeof(pack), "user");
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_inflight_user_task");
    }
    return 0;
}
