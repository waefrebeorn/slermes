/* gate: _pinned_summary_call_kwargs */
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
        WCUP_BEGIN("_pinned_summary_call_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *route = json_obj_get(fx, "route");
            static const char *fields[6] = {"provider", "model", "base_url", "api_key", "api_mode", "timeout"};
            for (int fi = 0; fi < 6; fi++) {
                json_t *v = route ? json_obj_get(route, fields[fi]) : NULL;
                if (!v || v->type == JSON_NULL) continue;
                char vb[512] = "";
{ json_t *vv = v;if (vv && vv->type == JSON_STRING) snprintf(vb, sizeof(vb), "%s", vv->str_val);else if (vv && vv->type == JSON_NUMBER) snprintf(vb, sizeof(vb), "%lld", (long long)vv->num_val);else if (vv && vv->type == JSON_BOOL) snprintf(vb, sizeof(vb), "%s", vv->bool_val ? "True" : "False");else snprintf(vb, sizeof(vb), "%s", ""); }
                if (v->type == JSON_STRING && !*v->str_val) continue;
                if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                char seg[1024];
                snprintf(seg, sizeof(seg), "%s=%s", fields[fi], vb);
                strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pinned_summary_call_kwargs");
    }
    return 0;
}
