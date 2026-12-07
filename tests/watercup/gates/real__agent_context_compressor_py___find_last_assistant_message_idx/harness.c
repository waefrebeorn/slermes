/* gate: _find_last_assistant_message_idx */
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
        WCUP_BEGIN("_find_last_assistant_message_idx");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msgs = json_obj_get(fx, "messages");
            long long head_end = (long long)(json_obj_get(fx, "head_end") && json_obj_get(fx, "head_end")->type == JSON_NUMBER ? json_obj_get(fx, "head_end")->num_val : 0.0);
            long long last_any = -1;
            long long found = -1;
            if (msgs && msgs->type == JSON_ARRAY) {
                for (long long i = (long long)msgs->c.count - 1; i >= head_end && i >= 0; i--) {
                    json_t *m = msgs->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *role = json_obj_get(m, "role");
                    json_t *summ = json_obj_get(m, "summary");
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) continue;
                    if (summ && summ->type == JSON_BOOL && summ->bool_val) continue;
                    if (last_any < 0) last_any = i;
                    json_t *content = json_obj_get(m, "content");
                    int textbearing = 0;
                    if (content && content->type == JSON_STRING && *content->str_val) {
                        const char *s = content->str_val;
                        while (*s && isspace((unsigned char)*s)) s++;
                        textbearing = *s != '\0';
                    } else if (content && content->type == JSON_ARRAY) {
                        for (size_t j = 0; j < content->c.count && !textbearing; j++) {
                            json_t *part = content->c.items[j];
                            if (!part || part->type != JSON_OBJECT) continue;
                            json_t *tv = json_obj_get(part, "text");
                            if (!tv || tv->type != JSON_STRING) tv = json_obj_get(part, "content");
                            if (tv && tv->type == JSON_STRING && *tv->str_val) {
                                const char *s = tv->str_val;
                                while (*s && isspace((unsigned char)*s)) s++;
                                if (*s) textbearing = 1;
                            }
                        }
                    }
                    if (textbearing) { found = i; break; }
                }
            }
            snprintf(pack, sizeof(pack), "%lld", found >= 0 ? found : last_any);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_last_assistant_message_idx");
    }
    return 0;
}
