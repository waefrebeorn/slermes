/* gate: _handle_platform_event_callback */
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
        WCUP_BEGIN("_handle_platform_event_callback");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *plat = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            char norm[256] = "";
            long long ni = 0;
            if (plat) {
                const char *s = plat;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                for (size_t i = 0; i < l && ni < (long long)sizeof(norm) - 1; i++) {
                    unsigned char c = (unsigned char)s[i];
                    norm[ni++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : (c == '-' ? '_' : c));
                }
                norm[ni] = '\0';
            }
            int valid = ni > 0;
            for (long long i = 0; i < ni && valid; i++) {
                unsigned char c = (unsigned char)norm[i];
                if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) valid = 0;
            }
            if (!valid) {
                snprintf(pack, sizeof(pack), "ERR400:invalid_platform");
            } else if ((json_obj_get(fx, "adapter_none") && json_obj_get(fx, "adapter_none")->type == JSON_BOOL && json_obj_get(fx, "adapter_none")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "ERR503:platform_unavailable");
            } else if ((json_obj_get(fx, "unsupported") && json_obj_get(fx, "unsupported")->type == JSON_BOOL && json_obj_get(fx, "unsupported")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "ERR503:platform_http_events_unsupported");
            } else if (!(json_obj_get(fx, "verify_ok") && json_obj_get(fx, "verify_ok")->type == JSON_BOOL && json_obj_get(fx, "verify_ok")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "ERR401:%s", (json_obj_get(fx, "verify_code") && json_obj_get(fx, "verify_code")->type == JSON_STRING ? json_obj_get(fx, "verify_code")->str_val : NULL) ? (json_obj_get(fx, "verify_code") && json_obj_get(fx, "verify_code")->type == JSON_STRING ? json_obj_get(fx, "verify_code")->str_val : NULL) : "");
            } else {
                snprintf(pack, sizeof(pack), "dispatched");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_platform_event_callback");
    }
    return 0;
}
