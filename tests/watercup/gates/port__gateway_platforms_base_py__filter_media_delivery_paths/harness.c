/* gate: filter_media_delivery_paths */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("filter_media_delivery_paths");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        pack[0] = '\0';
        {
            json_t *inp = json_obj_get(fx, "input");
            json_t *acc = json_obj_get(fx, "accepted");
            if (inp && inp->type == JSON_ARRAY) {
                int first = 1;
                for (size_t i = 0; i < inp->c.count; i++) {
                    json_t *e = inp->c.items[i];
                    const char *p = (e && e->type == JSON_OBJECT && json_obj_get(e, "path") && json_obj_get(e, "path")->type == JSON_STRING) ? json_obj_get(e, "path")->str_val : "";
                    const char *safe = NULL;
                    if (acc && acc->type == JSON_ARRAY) {
                        for (size_t k = 0; k < acc->c.count; k++) {
                            json_t *a = acc->c.items[k];
                            if (a && a->type == JSON_STRING && a->str_val && strcmp(a->str_val, p) == 0) safe = a->str_val;
                        }
                    }
                    if (safe) {
                        int voice = (e->type == JSON_OBJECT && json_obj_get(e, "voice") && json_obj_get(e, "voice")->type == JSON_BOOL && json_obj_get(e, "voice")->bool_val) ? 1 : 0;
                        if (!first) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                        first = 0;
                        char piece[1024];
                        snprintf(piece, sizeof(piece), "%s|%d", safe, voice);
                        strncat(pack, piece, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("filter_media_delivery_paths");
    }
    return 0;
}
