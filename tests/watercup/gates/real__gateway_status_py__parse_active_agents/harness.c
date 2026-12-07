/* gate: parse_active_agents */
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
        WCUP_BEGIN("parse_active_agents");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *raw = json_obj_get(fx, "raw");
            long long n = 0;
            if (raw && raw->type == JSON_NUMBER) { n = (long long)raw->num_val; if (n < 0) n = 0; }
            else if (raw && raw->type == JSON_STRING && *raw->str_val) {
                char *endp = NULL;
                long long v = strtoll(raw->str_val, &endp, 10);
                if (endp && *endp == '\0' && v > 0) n = v;
            }
            snprintf(pack, sizeof(pack), "%lld", n);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("parse_active_agents");
    }
    return 0;
}
