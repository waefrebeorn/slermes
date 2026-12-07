/* gate: normalize_updated_at */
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
        WCUP_BEGIN("normalize_updated_at");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *v = json_obj_get(fx, "value");
            if (v && v->type == JSON_STRING) {
                const char *s = v->str_val;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                char buf[128];
                if (l >= sizeof(buf)) l = sizeof(buf) - 1;
                memcpy(buf, s, l);
                buf[l] = '\0';
                int iso_ok = 0;
                if (l >= 19 && buf[4] == '-' && buf[7] == '-' && buf[10] == 'T' && buf[13] == ':' && buf[16] == ':') iso_ok = 1;
                if (!iso_ok) snprintf(pack, sizeof(pack), "none");
                else {
                    if (l > 0 && (buf[l - 1] == 'Z' || buf[l - 1] == 'z')) { buf[l - 1] = '\0'; l--; strncat(buf, "+00:00", sizeof(buf) - strlen(buf) - 1); }
                    else if (!strstr(buf, "+") && !(buf[19] == '-')) strncat(buf, "+00:00", sizeof(buf) - strlen(buf) - 1);
                    snprintf(pack, sizeof(pack), "%s", buf);
                }
            } else if (v && v->type == JSON_NUMBER) {
                const char *exp = (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL);
                double sec = v->num_val;
                if (sec < 946684800.0 || sec > 4102444800.0) snprintf(pack, sizeof(pack), "none");
                else snprintf(pack, sizeof(pack), "%s", exp ? exp : "none");
            } else {
                snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("normalize_updated_at");
    }
    return 0;
}
