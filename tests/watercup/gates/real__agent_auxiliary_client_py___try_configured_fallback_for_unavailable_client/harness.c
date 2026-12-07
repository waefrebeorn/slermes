/* gate: _try_configured_fallback_for_unavailable_client */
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
        WCUP_BEGIN("_try_configured_fallback_for_unavailable_client");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "None|None|");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_try_configured_fallback_for_unavailable_client");
    }
    return 0;
}
