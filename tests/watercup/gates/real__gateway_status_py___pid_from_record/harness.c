/* gate: _pid_from_record */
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
        WCUP_BEGIN("_pid_from_record");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *rec = json_obj_get(fx, "record");
            const char *key = (json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL);
            json_t *v = (rec && rec->type == JSON_OBJECT && key) ? json_obj_get(rec, key) : NULL;
            if (v && v->type == JSON_NUMBER) snprintf(pack, sizeof(pack), "%lld", (long long)v->num_val);
            else if (v && v->type == JSON_STRING && *v->str_val) {
                char *endp = NULL;
                long long n = strtoll(v->str_val, &endp, 10);
                if (endp && *endp == '\0' && endp != v->str_val) snprintf(pack, sizeof(pack), "%lld", n);
                else snprintf(pack, sizeof(pack), "none");
            } else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pid_from_record");
    }
    return 0;
}
