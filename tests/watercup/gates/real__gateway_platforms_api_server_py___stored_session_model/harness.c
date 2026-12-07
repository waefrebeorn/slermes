/* gate: _stored_session_model */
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
        WCUP_BEGIN("_stored_session_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *sess = json_obj_get(fx, "session");
            json_t *mv = (sess && sess->type == JSON_OBJECT) ? json_obj_get(sess, "model") : NULL;
            const char *stored = (mv && mv->type == JSON_STRING) ? mv->str_val : NULL;
            const char *mine = (json_obj_get(fx, "my_model") && json_obj_get(fx, "my_model")->type == JSON_STRING ? json_obj_get(fx, "my_model")->str_val : NULL);
            if (!stored || !*stored || (mine && strcmp(stored, mine) == 0)) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "%s", stored);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stored_session_model");
    }
    return 0;
}
