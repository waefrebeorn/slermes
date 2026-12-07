/* gate: _parse_cors_origins */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_parse_cors_core(const char *csv, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_cors_origins");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *vv = json_obj_get(fx, "value");
            char csv[4096] = "";
            const char *src = NULL;
            char joined[4096] = "";
            if (!vv || vv->type == JSON_NULL || (vv->type == JSON_BOOL && !vv->bool_val) ||
                (vv->type == JSON_STRING && !*vv->str_val) ||
                (vv->type == JSON_NUMBER && vv->num_val == 0.0)) {
                pack[0] = '\0';
            } else if (vv->type == JSON_STRING) {
                src = vv->str_val;
                gw_apis_parse_cors_core(src, pack, sizeof(pack));
            } else if (vv->type == JSON_ARRAY) {
                for (size_t i = 0; i < vv->c.count; i++) {
                    json_t *it = vv->c.items[i];
                    if (i) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    if (it && it->type == JSON_STRING) strncat(joined, it->str_val, sizeof(joined) - strlen(joined) - 1);
                    else if (it && it->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%lld", (long long)it->num_val);
                        strncat(joined, nb, sizeof(joined) - strlen(joined) - 1);
                    } else if (it && it->type == JSON_BOOL) strncat(joined, it->bool_val ? "True" : "False", sizeof(joined) - strlen(joined) - 1);
                }
                gw_apis_parse_cors_core(joined, pack, sizeof(pack));
            } else {
                gw_apis_parse_cors_core(csv, pack, sizeof(pack));
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_cors_origins");
    }
    return 0;
}
