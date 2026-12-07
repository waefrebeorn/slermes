/* gate: _transcript_has_real_user_turn */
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
        WCUP_BEGIN("_transcript_has_real_user_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "synthetic_flags");
            int found = 0;
            if (msgs && msgs->type == JSON_ARRAY)
                for (size_t i = 0; i < msgs->c.count && !found; i++) {
                    json_t *m = msgs->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *role = json_obj_get(m, "role");
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0) continue;
                    int synth = 0;
                    if (flags && flags->type == JSON_ARRAY && i < flags->c.count) {
                        json_t *fv = flags->c.items[i];
                        synth = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    if (!synth) found = 1;
                }
            snprintf(pack, sizeof(pack), "%%d", found);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_transcript_has_real_user_turn");
    }
    return 0;
}
