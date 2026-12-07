/* gate: _collect_path_mentions */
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
        WCUP_BEGIN("_collect_path_mentions");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            json_t *initial = json_obj_get(fx, "initial");
            char items[32][512];
            int nitems = 0;
            if (initial && initial->type == JSON_ARRAY)
                for (size_t i = 0; i < initial->c.count && nitems < 32; i++) {
                    json_t *it = initial->c.items[i];
                    if (it && it->type == JSON_STRING) snprintf(items[nitems++], sizeof(items[0]), "%s", it->str_val);
                }
            if (text) {
                size_t tl = strlen(text);
                for (size_t i = 0; i < tl; i++) {
                    int start_ok = 0;
                    if (text[i] == '/') start_ok = 1;
                    else if (text[i] == '~') start_ok = 1;
                    else if (i + 1 < tl && isalpha((unsigned char)text[i]) && text[i + 1] == ':' && i + 2 < tl && text[i + 2] == '\\') start_ok = 1;
                    if (!start_ok) continue;
                    size_t j = i;
                    while (j < tl) {
                        unsigned char c = (unsigned char)text[j];
                        if (isspace(c) || c == '`' || c == '\'' || c == '"' || c == ')' || c == ']' || c == '}' || c == '<' || c == '>') break;
                        j++;
                    }
                    if (j == i) continue;
                    char cand[512];
                    size_t cl = j - i;
                    if (cl >= sizeof(cand)) cl = sizeof(cand) - 1;
                    memcpy(cand, text + i, cl);
                    cand[cl] = '\0';
                    while (cl > 0 && (cand[cl - 1] == '.' || cand[cl - 1] == ',' || cand[cl - 1] == ':' || cand[cl - 1] == ';')) cand[--cl] = '\0';
                    if (!*cand) continue;
                    int dup = 0;
                    for (int k = 0; k < nitems; k++) if (strcmp(items[k], cand) == 0) dup = 1;
                    if (!dup && nitems < 12 && nitems < 32) snprintf(items[nitems++], sizeof(items[0]), "%s", cand);
                    i = j > 0 ? j - 1 : i;
                }
            }
            for (int i = 0; i < nitems; i++) {
                if (i) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, items[i], sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_collect_path_mentions");
    }
    return 0;
}
