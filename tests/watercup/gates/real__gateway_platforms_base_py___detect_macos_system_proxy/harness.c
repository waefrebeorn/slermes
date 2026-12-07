/* gate: _detect_macos_system_proxy */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_macos_proxy_core(const char *scutil_text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_detect_macos_system_proxy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mp[1024];
        gw_macos_proxy_core((json_obj_get(fx, "scutil") && json_obj_get(fx, "scutil")->type == JSON_STRING ? json_obj_get(fx, "scutil")->str_val : NULL), mp, sizeof(mp));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", mp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_detect_macos_system_proxy");
    }
    return 0;
}
