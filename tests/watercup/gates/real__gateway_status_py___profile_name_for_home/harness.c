/* gate: _profile_name_for_home */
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
        WCUP_BEGIN("_profile_name_for_home");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *p = (json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL);
            const char *out = "none";
            if (p) {
                char buf[1024];
                snprintf(buf, sizeof(buf), "%s", p);
                size_t l = strlen(buf);
                while (l > 1 && buf[l - 1] == '/') buf[--l] = '\0';
                char *slash = strrchr(buf, '/');
                if (slash && slash != buf) {
                    *slash = '\0';
                    char *pslash = strrchr(buf, '/');
                    const char *parent = pslash ? pslash + 1 : buf;
                    if (strcmp(parent, "profiles") == 0) out = slash + 1;
                }
            }
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_profile_name_for_home");
    }
    return 0;
}
