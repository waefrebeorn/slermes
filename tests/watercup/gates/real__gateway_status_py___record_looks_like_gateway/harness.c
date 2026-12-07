/* gate: _record_looks_like_gateway */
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
        WCUP_BEGIN("_record_looks_like_gateway");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *rec = json_obj_get(fx, "record");
            int out = 0;
            if (rec && rec->type == JSON_OBJECT) {
                json_t *kind = json_obj_get(rec, "kind");
                json_t *argv = json_obj_get(rec, "argv");
                if (kind && kind->type == JSON_STRING && strcmp(kind->str_val, "hermes-gateway") == 0 && argv && argv->type == JSON_ARRAY && argv->c.count > 0) {
                    char joined[1024] = "";
                    for (size_t i = 0; i < argv->c.count; i++) {
                        json_t *av = argv->c.items[i];
                        if (!av || av->type != JSON_STRING) continue;
                        if (*joined) strncat(joined, " ", sizeof(joined) - strlen(joined) - 1);
                        strncat(joined, av->str_val, sizeof(joined) - strlen(joined) - 1);
                    }
                    out = strstr(joined, "gateway run") || strstr(joined, "gateway/run.py") || strstr(joined, "gateway restart");
                }
            }
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_looks_like_gateway");
    }
    return 0;
}
