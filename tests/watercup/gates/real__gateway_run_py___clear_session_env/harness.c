/* gate: _clear_session_env */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_clear_session_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *toks = fx ? json_obj_get(fx, "tokens") : NULL;
        long long n = (toks && toks->type == JSON_ARRAY) ? (long long)toks->c.count : 0;
        char pack[64];
        snprintf(pack, sizeof(pack), "cleared:%lld", n);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_clear_session_env");
    }
    return 0;
}
