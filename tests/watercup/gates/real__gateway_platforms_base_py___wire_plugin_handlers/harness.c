/* gate: _wire_plugin_handlers */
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
        WCUP_BEGIN("_wire_plugin_handlers");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *facs = json_obj_get(fx, "factories");
            json_t *wired0 = json_obj_get(fx, "wired_before");
            int reset = !((json_obj_get(fx, "native_same") && json_obj_get(fx, "native_same")->type == JSON_BOOL && json_obj_get(fx, "native_same")->bool_val ? 1 : 0)) || !(json_obj_get(fx, "wired_before") != NULL);
            pack[0] = '\0';
            if (facs && facs->type == JSON_ARRAY)
                for (size_t i = 0; i < facs->c.count; i++) {
                    json_t *f = facs->c.items[i];
                    if (!f || f->type != JSON_OBJECT) continue;
                    json_t *qv = json_obj_get(f, "qualname");
                    json_t *pv = json_obj_get(f, "plugin");
                    const char *q = (qv && qv->type == JSON_STRING) ? qv->str_val : "";
                    const char *pn = (pv && pv->type == JSON_STRING) ? pv->str_val : "";
                    int seen = 0;
                    if (!reset && wired0 && wired0->type == JSON_ARRAY)
                        for (size_t w = 0; w < wired0->c.count; w++) {
                            json_t *wv = wired0->c.items[w];
                            if (!wv || wv->type != JSON_STRING) continue;
                            char keybuf[512];
                            snprintf(keybuf, sizeof(keybuf), "%s|%s", pn, q);
                            if (strcmp(wv->str_val, keybuf) == 0) seen = 1;
                        }
                    if (!seen) {
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, q, sizeof(pack) - strlen(pack) - 1);
                    }
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wire_plugin_handlers");
    }
    return 0;
}
