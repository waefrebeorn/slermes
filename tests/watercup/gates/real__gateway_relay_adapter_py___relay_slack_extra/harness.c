/* gate: _relay_slack_extra */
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
        WCUP_BEGIN("_relay_slack_extra");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *extra = json_obj_get(fx, "extra");
            json_t *src = extra;
            if (extra && extra->type == JSON_OBJECT) {
                json_t *sub = json_obj_get(extra, "slack");
                if (sub && sub->type == JSON_OBJECT) src = sub;
            }
            if (src && src->type == JSON_OBJECT)
                for (size_t i = 0; i < src->c.count; i++) {
                    json_t *v = src->c.items[i];
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    char seg[256];
                    if (v && v->type == JSON_STRING) snprintf(seg, sizeof(seg), "%s=%s", src->c.keys[i], v->str_val);
                    else if (v && v->type == JSON_BOOL) snprintf(seg, sizeof(seg), "%s=%s", src->c.keys[i], v->bool_val ? "True" : "False");
                    else snprintf(seg, sizeof(seg), "%s=other", src->c.keys[i]);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_relay_slack_extra");
    }
    return 0;
}
