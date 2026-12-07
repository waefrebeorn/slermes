/* gate: _parse_session_model_config */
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
        WCUP_BEGIN("_parse_session_model_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *raw = json_obj_get(fx, "raw");
            json_t *obj = NULL;
            if (raw && raw->type == JSON_OBJECT) {
                obj = raw;
            } else if (raw && raw->type == JSON_STRING && *raw->str_val) {
                char *copy = strdup(raw->str_val);
                char *err2 = NULL;
                json_t *parsed = json_parse(copy, &err2);
                free(copy);
                if (parsed && parsed->type == JSON_OBJECT) obj = parsed;
            }
            if (obj) {
                for (size_t i = 0; i < obj->c.count; i++) {
                    json_t *v = obj->c.items[i];
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, obj->c.keys[i], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        if (v->num_val == (long long)v->num_val) snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                        else snprintf(nb, sizeof(nb), "%%g", v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_BOOL) strncat(pack, v->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NULL) strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                    else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_session_model_config");
    }
    return 0;
}
