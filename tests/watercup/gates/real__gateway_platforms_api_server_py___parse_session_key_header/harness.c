/* gate: _parse_session_key_header */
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
        WCUP_BEGIN("_parse_session_key_header");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *raw0 = (json_obj_get(fx, "header") && json_obj_get(fx, "header")->type == JSON_STRING ? json_obj_get(fx, "header")->str_val : NULL) ? (json_obj_get(fx, "header") && json_obj_get(fx, "header")->type == JSON_STRING ? json_obj_get(fx, "header")->str_val : NULL) : "";
            char raw[512];
            snprintf(raw, sizeof(raw), "%s", raw0);
            /* strip */
            char *s = raw;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t l = strlen(s);
            while (l > 0 && isspace((unsigned char)s[l - 1])) s[--l] = '\0';
            if (!*s) {
                snprintf(pack, sizeof(pack), "none|none");
            } else if (!((json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL) && *(json_obj_get(fx, "api_key") && json_obj_get(fx, "api_key")->type == JSON_STRING ? json_obj_get(fx, "api_key")->str_val : NULL))) {
                snprintf(pack, sizeof(pack), "none|E403");
            } else if ((json_obj_get(fx, "has_ctrl") && json_obj_get(fx, "has_ctrl")->type == JSON_BOOL && json_obj_get(fx, "has_ctrl")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "none|invalid:Invalid session key");
            } else if (l > 256) {
                snprintf(pack, sizeof(pack), "none|invalid:Session key too long");
            } else {
                snprintf(pack, sizeof(pack), "%s|none", s);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_session_key_header");
    }
    return 0;
}
