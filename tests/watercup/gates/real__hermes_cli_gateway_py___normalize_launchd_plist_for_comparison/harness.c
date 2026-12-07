/* gate: _normalize_launchd_plist_for_comparison */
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
        WCUP_BEGIN("_normalize_launchd_plist_for_comparison");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            const char *normalized = (json_obj_get(fx, "normalized") && json_obj_get(fx, "normalized")->type == JSON_STRING ? json_obj_get(fx, "normalized")->str_val : NULL);
            (void)text;
            snprintf(pack, sizeof(pack), "%s", normalized ? normalized : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_launchd_plist_for_comparison");
    }
    return 0;
}
