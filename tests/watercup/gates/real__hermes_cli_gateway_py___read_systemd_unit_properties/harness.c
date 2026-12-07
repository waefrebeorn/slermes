/* gate: _read_systemd_unit_properties */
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
        WCUP_BEGIN("_read_systemd_unit_properties");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *props = json_obj_get(fx, "props");
            if (props && props->type == JSON_OBJECT)
                for (size_t i = 0; i < props->c.count; i++) {
                    json_t *v = props->c.items[i];
                    if (!v || v->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                    char seg[512];
                    snprintf(seg, sizeof(seg), "%s=%s", props->c.keys[i], v->str_val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_systemd_unit_properties");
    }
    return 0;
}
