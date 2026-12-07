/* gate: _build_user_local_paths */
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
        WCUP_BEGIN("_build_user_local_paths");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            static const char *rel[4] = {".local/bin", ".cargo/bin", "go/bin", ".npm-global/bin"};
            json_t *exists = json_obj_get(fx, "exists");
            json_t *entries = json_obj_get(fx, "path_entries");
            for (int i = 0; i < 4; i++) {
                json_t *target_i = NULL;
                (void)target_i;
                int ex = 0;
                if (exists && exists->type == JSON_ARRAY && (size_t)i < exists->c.count) {
                    json_t *ev = exists->c.items[i];
                    ex = ev && ev->type == JSON_BOOL && ev->bool_val;
                }
                int in_entries = 0;
                if (entries && entries->type == JSON_ARRAY)
                    for (size_t k = 0; k < entries->c.count; k++) {
                        json_t *ev = entries->c.items[k];
                        if (ev && ev->type == JSON_STRING && strcmp(ev->str_val, rel[i]) == 0) in_entries = 1;
                    }
                if (ex && !in_entries) {
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, rel[i], sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_user_local_paths");
    }
    return 0;
}
