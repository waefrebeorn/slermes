/* gate: _coerce_flag */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);static int gw_truthy_str(const char *s) {
    if (!s) return 0;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t l = strlen(s);
    while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
    char buf[64];
    if (l >= sizeof(buf)) l = sizeof(buf) - 1;
    for (size_t i = 0; i < l; i++) buf[i] = (char)tolower((unsigned char)s[i]);
    buf[l] = '\0';
    return !strcmp(buf, "1") || !strcmp(buf, "true") || !strcmp(buf, "yes") || !strcmp(buf, "on");
}
static int gw_falsy_str(const char *s) {
    if (!s) return 0;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t l = strlen(s);
    while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
    char buf[64];
    if (l >= sizeof(buf)) l = sizeof(buf) - 1;
    for (size_t i = 0; i < l; i++) buf[i] = (char)tolower((unsigned char)s[i]);
    buf[l] = '\0';
    return !strcmp(buf, "0") || !strcmp(buf, "false") || !strcmp(buf, "no") || !strcmp(buf, "off");
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_flag");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *raw = json_obj_get(fx, "raw");
            int dflt = (json_obj_get(fx, "default") && json_obj_get(fx, "default")->type == JSON_BOOL && json_obj_get(fx, "default")->bool_val ? 1 : 0);
            int out;
            if (!raw || raw->type == JSON_NULL) out = dflt;
            else if (raw->type == JSON_BOOL) out = raw->bool_val ? 1 : 0;
            else if (raw->type == JSON_STRING) out = gw_truthy_str(raw->str_val);
            else if (raw->type == JSON_NUMBER) {
                char nb[64];
                if (raw->num_val == (long long)raw->num_val) snprintf(nb, sizeof(nb), "%lld", (long long)raw->num_val);
                else snprintf(nb, sizeof(nb), "%g", raw->num_val);
                out = gw_truthy_str(nb);
            } else out = 0;
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_flag");
    }
    return 0;
}
