/* gate: _slack_unfurl_hints */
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
        WCUP_BEGIN("_slack_unfurl_hints");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *plat = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            int is_slack = plat && strcmp(plat, "slack") == 0;
            if (!is_slack) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                json_t *extra = json_obj_get(fx, "extra");
                static const char *knobs[2] = {"unfurl_links", "unfurl_media"};
                for (int i = 0; i < 2; i++) {
                    json_t *v = extra ? json_obj_get(extra, knobs[i]) : NULL;
                    int have = 0, on = 0;
                    if (v && v->type == JSON_BOOL) { have = 1; on = v->bool_val; }
                    else if (v && v->type == JSON_STRING && (gw_truthy_str(v->str_val) || gw_falsy_str(v->str_val))) { have = 1; on = gw_truthy_str(v->str_val); }
                    if (have) {
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        char seg[128];
                        snprintf(seg, sizeof(seg), "%s=%s", knobs[i], on ? "True" : "False");
                        strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                    }
                }
                if (!*pack) snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_slack_unfurl_hints");
    }
    return 0;
}
