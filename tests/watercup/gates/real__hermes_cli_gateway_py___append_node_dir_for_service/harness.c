/* gate: _append_node_dir_for_service */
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
        WCUP_BEGIN("_append_node_dir_for_service");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *entries = json_obj_get(fx, "path_entries");
            json_t *managed = json_obj_get(fx, "managed_dirs");
            if (entries && entries->type == JSON_ARRAY)
                for (size_t i = 0; i < entries->c.count; i++) {
                    json_t *ev = entries->c.items[i];
                    if (!ev || ev->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, ev->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            if (managed && managed->type == JSON_ARRAY)
                for (size_t i = 0; i < managed->c.count; i++) {
                    json_t *ev = managed->c.items[i];
                    if (!ev || ev->type != JSON_STRING) continue;
                    int present = 0;
                    if (entries && entries->type == JSON_ARRAY)
                        for (size_t k = 0; k < entries->c.count; k++) {
                            json_t *cv = entries->c.items[k];
                            if (cv && cv->type == JSON_STRING && strcmp(cv->str_val, ev->str_val) == 0) present = 1;
                        }
                    if (!present) {
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, ev->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_append_node_dir_for_service");
    }
    return 0;
}
