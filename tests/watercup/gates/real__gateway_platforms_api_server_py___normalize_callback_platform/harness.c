/* gate: _normalize_callback_platform */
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
        WCUP_BEGIN("_normalize_callback_platform");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *v0 = (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL) ? (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL) : "";
            char norm[256];
            size_t n = 0;
            for (size_t i = 0; v0[i] && n < sizeof(norm) - 1; i++) {
                unsigned char c = (unsigned char)v0[i];
                if (isspace(c) && (i == 0 || v0[i + 1] == '\0')) continue;
                norm[n++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : (c == '-' ? '_' : c));
            }
            norm[n] = '\0';
            /* strip both ends again after transform (mirror of strip before lower: leading spaces dropped above only at edges simpler: trim) */
            char *s = norm;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t l = strlen(s);
            while (l > 0 && isspace((unsigned char)s[l - 1])) s[--l] = '\0';
            int ok = *s != '\0';
            for (size_t i = 0; s[i] && ok; i++) {
                unsigned char c = (unsigned char)s[i];
                if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) ok = 0;
            }
            snprintf(pack, sizeof(pack), "%s", ok ? s : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_callback_platform");
    }
    return 0;
}
