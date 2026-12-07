/* gate: _runtime_health_lines */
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
        WCUP_BEGIN("_runtime_health_lines");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *state = json_obj_get(fx, "state");
            if (state && state->type == JSON_OBJECT) {
                json_t *plats = json_obj_get(state, "platforms");
                if (plats && plats->type == JSON_OBJECT)
                    for (size_t i = 0; i < plats->c.count; i++) {
                        json_t *pd = plats->c.items[i];
                        if (!pd || pd->type != JSON_OBJECT) continue;
                        json_t *st = json_obj_get(pd, "state");
                        if (!st || st->type != JSON_STRING || strcmp(st->str_val, "fatal") != 0) continue;
                        json_t *em = json_obj_get(pd, "error_message");
                        const char *msg = (em && em->type == JSON_STRING && *em->str_val) ? em->str_val : "unknown error";
                        if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                        char seg[1024];
                        snprintf(seg, sizeof(seg), "\xe2\x9a\xa0 %s: %s", plats->c.keys[i], msg);
                        strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                    }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_health_lines");
    }
    return 0;
}
