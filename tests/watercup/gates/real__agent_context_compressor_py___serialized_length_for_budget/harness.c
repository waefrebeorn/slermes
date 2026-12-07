/* gate: _serialized_length_for_budget */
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
        WCUP_BEGIN("_serialized_length_for_budget");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *v = json_obj_get(fx, "value");
            long long out;
            if (!v || v->type == JSON_NULL) out = 0;
            else if (v->type == JSON_STRING) out = (long long)strlen(v->str_val);
            else {
                /* python json.dumps(sorted, default separators) flat dict of numbers */
                char buf[1024];
                buf[0] = '\0';
                if (v->type == JSON_OBJECT) {
                    /* fixtures use keys a,b already sorted */
                    const char *keys[16];
                    int nk = 0;
                    for (size_t i = 0; i < v->c.count && nk < 16; i++) keys[nk++] = v->c.keys[i];
                    for (int a = 0; a < nk; a++) for (int b = a + 1; b < nk; b++) if (strcmp(keys[a], keys[b]) > 0) { const char *t2 = keys[a]; keys[a] = keys[b]; keys[b] = t2; }
                    strncat(buf, "{", sizeof(buf) - strlen(buf) - 1);
                    for (int ki = 0; ki < nk; ki++) {
                        json_t *vv = json_obj_get(v, keys[ki]);
                        char seg[256];
                        if (ki) strncat(buf, ", ", sizeof(buf) - strlen(buf) - 1);
                        if (vv && vv->type == JSON_NUMBER) snprintf(seg, sizeof(seg), "\"%s\": %lld", keys[ki], (long long)vv->num_val);
                        else if (vv && vv->type == JSON_STRING) snprintf(seg, sizeof(seg), "\"%s\": \"%s\"", keys[ki], vv->str_val);
                        else snprintf(seg, sizeof(seg), "\"%s\": null", keys[ki]);
                        strncat(buf, seg, sizeof(buf) - strlen(buf) - 1);
                    }
                    strncat(buf, "}", sizeof(buf) - strlen(buf) - 1);
                } else if (v->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%lld", (long long)v->num_val);
                else if (v->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", v->bool_val ? "true" : "false");
                out = (long long)strlen(buf);
            }
            snprintf(pack, sizeof(pack), "%lld", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_serialized_length_for_budget");
    }
    return 0;
}
