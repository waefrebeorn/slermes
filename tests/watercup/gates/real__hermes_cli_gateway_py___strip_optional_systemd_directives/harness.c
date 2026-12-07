/* gate: _strip_optional_systemd_directives */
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
        WCUP_BEGIN("_strip_optional_systemd_directives");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            int first = 1;
            if (text) {
                const char *p = text;
                while (*p) {
                    const char *eol = strchr(p, '\n');
                    size_t len = eol ? (size_t)(eol - p) : strlen(p);
                    char linebuf[1024];
                    if (len >= sizeof(linebuf)) len = sizeof(linebuf) - 1;
                    memcpy(linebuf, p, len);
                    linebuf[len] = '\0';
                    const char *s = linebuf;
                    while (*s && isspace((unsigned char)*s)) s++;
                    size_t sl = strlen(s);
                    while (sl > 0 && isspace((unsigned char)s[sl - 1])) sl--;
                    int is_dir = sl > 0 && s[0] != '#';
                    int drop = 0;
                    if (is_dir) {
                        char keybuf[512];
                        size_t km = sl;
                        const char *eq = memchr(s, '=', sl);
                        if (eq) km = (size_t)(eq - s);
                        while (km > 0 && isspace((unsigned char)s[km - 1])) km--;
                        if (km >= sizeof(keybuf)) km = sizeof(keybuf) - 1;
                        memcpy(keybuf, s, km);
                        keybuf[km] = '\0';
                        if (!strcmp(keybuf, "RestartMaxDelaySec") || !strcmp(keybuf, "RestartSteps")) drop = 1;
                    }
                    if (!drop) {
                        if (!first) strncat(pack, "\n", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, linebuf, sizeof(pack) - strlen(pack) - 1);
                        first = 0;
                    }
                    p = eol ? eol + 1 : p + strlen(p);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_optional_systemd_directives");
    }
    return 0;
}
