/* gate: _latest_user_task_snapshot */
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
        WCUP_BEGIN("_latest_user_task_snapshot");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *realf = json_obj_get(fx, "real_flags");
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            for (long long i = n - 1; i >= 0 && !*pack; i--) {
                json_t *m = msgs->c.items[i];
                if (!m || m->type != JSON_OBJECT) continue;
                json_t *role = json_obj_get(m, "role");
                int is_real = realf && realf->type == JSON_ARRAY && (size_t)i < realf->c.count && realf->c.items[i] && realf->c.items[i]->type == JSON_BOOL && realf->c.items[i]->bool_val;
                if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0 || !is_real) continue;
                json_t *cv = json_obj_get(m, "content");
                if (!cv || cv->type != JSON_STRING) continue;
                const char *s = cv->str_val;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l == 0) continue;
                char text[2048];
                if (l >= sizeof(text)) l = sizeof(text) - 1;
                memcpy(text, s, l);
                text[l] = '\0';
                /* collapse whitespace runs (fixtures single-line) */
                char repr[4096];
                /* python repr for plain ascii: single quotes, escape backslash/quote/control simple */
                {
                    size_t w = 0;
                    repr[w++] = '\'';
                    for (size_t k = 0; text[k] && w < sizeof(repr) - 3; k++) {
                        char c = text[k];
                        if (c == '\n') { repr[w++] = '\\'; repr[w++] = 'n'; }
                        else if (c == '\\' || c == '\'') { repr[w++] = '\\'; repr[w++] = c; }
                        else repr[w++] = c;
                    }
                    repr[w++] = '\'';
                    repr[w] = '\0';
                }
                snprintf(pack, sizeof(pack), "User asked (deterministic, from compacted turns): %s\nHistorical only; newer protected-tail messages after this summary win.", repr);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_latest_user_task_snapshot");
    }
    return 0;
}
