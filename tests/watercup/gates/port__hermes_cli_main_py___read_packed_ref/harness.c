/* gate: _read_packed_ref */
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
        WCUP_BEGIN("_read_packed_ref");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *want = (json_obj_get(fx, "ref") && json_obj_get(fx, "ref")->type == JSON_STRING ? json_obj_get(fx, "ref")->str_val : NULL);
            const char *content = (json_obj_get(fx, "packed_refs") && json_obj_get(fx, "packed_refs")->type == JSON_STRING ? json_obj_get(fx, "packed_refs")->str_val : NULL);
            const char *out = "none";
            if (content) {
                const char *p = content;
                while (*p) {
                    const char *eol = strchr(p, '\n');
                    size_t len = eol ? (size_t)(eol - p) : strlen(p);
                    char linebuf[512];
                    if (len >= sizeof(linebuf)) len = sizeof(linebuf) - 1;
                    memcpy(linebuf, p, len);
                    linebuf[len] = '\0';
                    if (linebuf[0] && linebuf[0] != '#' && linebuf[0] != '^' && want) {
                        char *sp = strchr(linebuf, ' ');
                        if (sp) {
                            *sp = '\0';
                            const char *refname = sp + 1;
                            while (*refname && isspace((unsigned char)*refname)) refname++;
                            size_t rl = strlen(refname);
                            while (rl > 0 && isspace((unsigned char)refname[rl - 1])) rl--;
                            if (rl == strlen(want) && !strncmp(refname, want, rl)) out = linebuf;
                        }
                    }
                    if (strcmp(out, "none") != 0) break;
                    p = eol ? eol + 1 : p + len;
                }
            }
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_packed_ref");
    }
    return 0;
}
