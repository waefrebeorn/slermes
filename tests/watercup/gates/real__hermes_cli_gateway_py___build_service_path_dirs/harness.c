/* gate: _build_service_path_dirs */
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
        WCUP_BEGIN("_build_service_path_dirs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            static const char *rel[3] = {"proj/node_modules/.bin", "home/node/bin", "home/node_modules/.bin"};
            json_t *exists = json_obj_get(fx, "exists");
            for (int i = 0; i < 3; i++) {
                int ex = 0;
                if (exists && exists->type == JSON_ARRAY && (size_t)i < exists->c.count) {
                    json_t *ev = exists->c.items[i];
                    ex = ev && ev->type == JSON_BOOL && ev->bool_val;
                }
                if (ex) {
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
        WCUP_END("_build_service_path_dirs");
    }
    return 0;
}
