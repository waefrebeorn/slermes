/* gate: filter_local_delivery_paths */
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
        WCUP_BEGIN("filter_local_delivery_paths");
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
                    const char *p = (e && e->type == JSON_STRING) ? e->str_val : NULL;
                    if (!p) continue;
                    int ok = 0;
                    if (acc && acc->type == JSON_ARRAY) {
                        for (size_t k = 0; k < acc->c.count; k++) {
                            json_t *a = acc->c.items[k];
                            if (a && a->type == JSON_STRING && a->str_val && strcmp(a->str_val, p) == 0) ok = 1;
                        }
                    }
                    if (ok) {
                        if (!first) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                        first = 0;
                        strncat(pack, p, sizeof(pack) - strlen(pack) - 1);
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
        WCUP_END("filter_local_delivery_paths");
    }
    return 0;
}
