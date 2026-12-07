/* gate: _pop_prompt */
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
        WCUP_BEGIN("_pop_prompt");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *pending = json_obj_get(fx, "pending");
            const char *pid = (json_obj_get(fx, "prompt_id") && json_obj_get(fx, "prompt_id")->type == JSON_STRING ? json_obj_get(fx, "prompt_id")->str_val : NULL);
            double now = (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            const char *label = NULL;
            long long remaining = 0;
            if (pending && pending->type == JSON_OBJECT) {
                json_t *state = pid ? json_obj_get(pending, pid) : NULL;
                for (size_t i = 0; i < pending->c.count; i++) if (strcmp(pending->c.keys[i], pid ? pid : "")) remaining++;
                if (state && state->type == JSON_OBJECT) {
                    json_t *ev = json_obj_get(state, "expires_at");
                    double exp = (ev && ev->type == JSON_NUMBER) ? ev->num_val : 0;
                    json_t *lv = json_obj_get(state, "label");
                    if (exp >= now && lv && lv->type == JSON_STRING) label = lv->str_val;
                }
            }
            snprintf(pack, sizeof(pack), "%s|%lld", label ? label : "none", remaining);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pop_prompt");
    }
    return 0;
}
