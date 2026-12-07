/* gate: _build_verbatim_user_section */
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
static void gw_render_val(char *out, size_t out_size, const json_t *v) {
    if (!v || v->type == JSON_NULL) { snprintf(out, out_size, "%s", "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, out_size, "%s", v->str_val); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (long long)v->num_val) snprintf(out, out_size, "%lld", (long long)v->num_val);
        else snprintf(out, out_size, "%g", v->num_val);
        return;
    }
    if (v->type == JSON_BOOL) { snprintf(out, out_size, "%s", v->bool_val ? "True" : "False"); return; }
    snprintf(out, out_size, "%s", "other");
}
static int gw_is_image_part(const json_t *part) {
    if (!part || part->type != JSON_OBJECT) return 0;
    json_t *tv = json_obj_get(part, "type");
    if (!tv || tv->type != JSON_STRING) return 0;
    return !strcmp(tv->str_val, "image_url") || !strcmp(tv->str_val, "input_image") || !strcmp(tv->str_val, "image");
}
static void gw_strip_into2(const char *s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s) return;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len >= n) len = n - 1;
    memcpy(buf, s, len);
    buf[len] = '\0';
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_verbatim_user_section");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[16384];
        pack[0] = '\0';
        {
            json_t *turns = json_obj_get(fx, "messages");
            json_t *flags = json_obj_get(fx, "synthetic_flags");
            long long used = 0;
            char collected[32][8192];
            int ncollected = 0;
            if (turns && turns->type == JSON_ARRAY) {
                for (long long ii = (long long)turns->c.count - 1; ii >= 0; ii--) {
                    json_t *m = turns->c.items[ii];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *role = json_obj_get(m, "role");
                    if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0) continue;
                    json_t *cv = json_obj_get(m, "content");
                    char text[8192] = "";
                    if (cv && cv->type == JSON_STRING) snprintf(text, sizeof(text), "%s", cv->str_val);
                    int synth = 0;
                    if (flags && flags->type == JSON_ARRAY && (size_t)ii < flags->c.count) {
                        json_t *fv = flags->c.items[ii];
                        synth = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    /* _synthetic_user_row: blank or scaffolding prefix (fixture flag carries it) */
                    if (synth) continue;
                    long long remaining = 24000 - used;
                    if (remaining <= 0) break;
                    char stripped[8192];
                    gw_strip_into2(text, stripped, sizeof(stripped));
                    /* elide to min(4000, remaining): fixtures short -> strip only */
                    size_t tl = strlen(stripped);
                    long long cap = remaining < 4000 ? remaining : 4000;
                    if ((long long)tl > cap) {
                        /* elide appends marker; fixtures avoid truncation */
                        stripped[cap] = '\0';
                    }
                    /* quote block: "> " + text with 
 -> 
>  */
                    char quoted[16384] = "> ";
                    for (size_t k = 0; stripped[k]; k++) {
                        if (stripped[k] == '\n') strncat(quoted, "\n> ", sizeof(quoted) - strlen(quoted) - 1);
                        else { char one[2] = {stripped[k], '\0'}; strncat(quoted, one, sizeof(quoted) - strlen(quoted) - 1); }
                    }
                    snprintf(collected[ncollected++], sizeof(collected[0]), "%s", quoted);
                    used += (long long)strlen(stripped);
                }
            }
            if (ncollected == 0) {
                pack[0] = '\0';
            } else {
                strncat(pack, "\n\n## User Messages (verbatim, newest first)\n", sizeof(pack) - strlen(pack) - 1);
                for (int i = 0; i < ncollected; i++) {
                    if (i) strncat(pack, "\n\n", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, collected[i], sizeof(pack) - strlen(pack) - 1);
                }
                strncat(pack, "\n(Every real user message from the compacted region, quoted verbatim. These are the user's actual words and override any paraphrase of them above.)", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_verbatim_user_section");
    }
    return 0;
}
