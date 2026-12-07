/* gate: _expected_windows_pe_machines */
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
#include <stdint.h>
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_expected_windows_pe_machines");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *vals = json_obj_get(fx, "expected");
            pack[0] = '\0';
            if (vals && vals->type == JSON_ARRAY)
                for (size_t i = 0; i < vals->c.count; i++) {
                    json_t *vv = vals->c.items[i];
                    if (!vv || vv->type != JSON_NUMBER) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    char seg[32];
                    snprintf(seg, sizeof(seg), "%lld", (long long)vv->num_val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_expected_windows_pe_machines");
    }
    return 0;
}
