/* gate: _read_systemd_user_from_unit */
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
        WCUP_BEGIN("_read_systemd_user_from_unit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "file_exists") && json_obj_get(fx, "file_exists")->type == JSON_BOOL && json_obj_get(fx, "file_exists")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                const char *content = (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL);
                const char *found = NULL;
                if (content) {
                    const char *p = content;
                    while (*p && !found) {
                        const char *eol = strchr(p, '\n');
                        size_t len = eol ? (size_t)(eol - p) : strlen(p);
                        if (len >= 5 && !strncmp(p, "User=", 5)) {
                            const char *v = p + 5;
                            size_t vl = len - 5;
                            while (vl > 0 && isspace((unsigned char)v[vl - 1])) vl--;
                            while (*v && isspace((unsigned char)*v)) { v++; vl--; }
                            char buf[256];
                            if (vl >= sizeof(buf)) vl = sizeof(buf) - 1;
                            memcpy(buf, v, vl);
                            buf[vl] = '\0';
                            if (*buf) found = buf;
                            break;
                        }
                        p = eol ? eol + 1 : p + len;
                    }
                }
                snprintf(pack, sizeof(pack), "%s", found ? found : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_systemd_user_from_unit");
    }
    return 0;
}
