/* gate: _str_arg */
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
        WCUP_BEGIN("_str_arg");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *args = json_obj_get(fx, "args");
            const char *key = (json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL);
            json_t *v = (args && args->type == JSON_OBJECT && key) ? json_obj_get(args, key) : NULL;
            const char *dflt = (json_obj_get(fx, "default") && json_obj_get(fx, "default")->type == JSON_STRING ? json_obj_get(fx, "default")->str_val : NULL);
            if (!v) v = NULL;
            if (v && v->type == JSON_STRING) snprintf(pack, sizeof(pack), "%s", v->str_val);
            else if (!v || v->type == JSON_NULL) snprintf(pack, sizeof(pack), "%s", dflt ? dflt : "");
            else if (v->type == JSON_NUMBER) {
                if (v->num_val == (long long)v->num_val) snprintf(pack, sizeof(pack), "%lld", (long long)v->num_val);
                else snprintf(pack, sizeof(pack), "%g", v->num_val);
            } else if (v->type == JSON_BOOL) snprintf(pack, sizeof(pack), "%s", v->bool_val ? "True" : "False");
            else snprintf(pack, sizeof(pack), "%s", "other");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_str_arg");
    }
    return 0;
}
