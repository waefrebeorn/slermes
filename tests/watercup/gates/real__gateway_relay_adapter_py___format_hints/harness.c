/* gate: _format_hints */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
/* traced copy of the static port format_hints() in src/gateway/relay/relay_adapter_flow.c */static int gw_truthy_str(const char *s) {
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
        WCUP_BEGIN("_format_hints");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = 0;   /* strncat below read uninitialised stack: the cup carried garbage */
        {
            json_t *desc = json_obj_get(fx, "descriptor");
            int supports = desc && desc->type == JSON_OBJECT && json_obj_get(desc, "supports_block_formatting") && json_obj_get(desc, "supports_block_formatting")->type == JSON_BOOL && json_obj_get(desc, "supports_block_formatting")->bool_val;
            if (!desc || desc->type != JSON_OBJECT || !supports) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                json_t *extra = json_obj_get(fx, "extra");
                static const char *knobs[2] = {"rich_blocks", "markdown_blocks"};
                for (int i = 0; i < 2; i++) {
                    json_t *v = extra ? json_obj_get(extra, knobs[i]) : NULL;
                    int on = 0;
                    if (v && v->type == JSON_BOOL) on = v->bool_val;
                    else if (v && v->type == JSON_STRING) on = gw_truthy_str(v->str_val);
                    else if (v && v->type == JSON_NUMBER) on = 0;
                    if (on) {
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        char seg[128];
                        snprintf(seg, sizeof(seg), "%s=True", knobs[i]);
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
        WCUP_END("_format_hints");
    }
    return 0;
}
