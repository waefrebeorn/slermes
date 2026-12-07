/* gate: _normalize_session_source */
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
        WCUP_BEGIN("_normalize_session_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *v0 = (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL);
            char norm[256] = "";
            if (v0) {
                size_t n = 0;
                for (size_t i = 0; v0[i] && n < sizeof(norm) - 1; i++) norm[n++] = tolower((unsigned char)v0[i]);
                norm[n] = '\0';
                char *s = norm;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) s[--l] = '\0';
                memmove(norm, s, strlen(s) + 1);
            }
            static const char *allowed[9] = {"api_server", "hermes_browser", "browser", "cli", "telegram", "discord", "slack", "desktop", "dashboard"};
            int found = 0;
            for (int i = 0; i < 9; i++) if (strcmp(norm, allowed[i]) == 0) found = 1;
            snprintf(pack, sizeof(pack), "%s", !found ? "api_server" : (strcmp(norm, "browser") == 0 ? "hermes_browser" : norm));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_session_source");
    }
    return 0;
}
