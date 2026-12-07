/* gate: _derive_auto_focus_topic */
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
        WCUP_BEGIN("_derive_auto_focus_topic");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "synthetic_flags");
            char cands[3][512];
            int ncand = 0;
            if (msgs && msgs->type == JSON_ARRAY) {
                for (long long ii = (long long)msgs->c.count - 1; ii >= 0 && ncand < 3; ii--) {
                    json_t *m = msgs->c.items[ii];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *role = json_obj_get(m, "role");
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0) continue;
                    int synth = 0;
                    if (flags && flags->type == JSON_ARRAY && (size_t)ii < flags->c.count) {
                        json_t *fv = flags->c.items[ii];
                        synth = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    if (synth) continue;
                    json_t *dk = json_obj_get(m, "display_kind");
                    if (dk && dk->type != JSON_NULL && !(dk->type == JSON_STRING && !*dk->str_val)) continue;
                    json_t *cv = json_obj_get(m, "content");
                    char text[1024] = "";
                    if (cv && cv->type == JSON_STRING) snprintf(text, sizeof(text), "%s", cv->str_val);
                    /* strip + whitespace-normalize */
                    char norm[1024];
                    {
                        size_t w = 0;
                        int in_ws = 1;
                        for (size_t k = 0; text[k] && w < sizeof(norm) - 1; k++) {
                            unsigned char c = (unsigned char)text[k];
                            if (isspace(c)) { if (!in_ws) { norm[w++] = ' '; in_ws = 1; } }
                            else { norm[w++] = (char)c; in_ws = 0; }
                        }
                        while (w > 0 && norm[w - 1] == ' ') w--;
                        norm[w] = '\0';
                        snprintf(text, sizeof(text), "%s", norm);
                    }
                    if (!*text) continue;
                    size_t tl = strlen(text);
                    if (tl > 260) {
                        /* truncate to 259 chars rstrip + ellipsis (utf8 ellipsis: fixtures ascii) */
                        size_t cut = 259;
                        while (cut > 0 && isspace((unsigned char)text[cut - 1])) cut--;
                        text[cut] = '\0';
                        strncat(text, "\xe2\x80\xa6", sizeof(text) - strlen(text) - 1);
                    }
                    snprintf(cands[ncand++], sizeof(cands[0]), "%s", text);
                }
            }
            if (ncand == 0) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                strncat(pack, "Recent user focus:", sizeof(pack) - strlen(pack) - 1);
                for (int i = ncand - 1; i >= 0; i--) {
                    strncat(pack, "\n- ", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, cands[i], sizeof(pack) - strlen(pack) - 1);
                }
                if (strlen(pack) > 700) {
                    size_t cut = 699;
                    while (cut > 0 && isspace((unsigned char)pack[cut - 1])) cut--;
                    pack[cut] = '\0';
                    strncat(pack, "\xe2\x80\xa6", sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_derive_auto_focus_topic");
    }
    return 0;
}
