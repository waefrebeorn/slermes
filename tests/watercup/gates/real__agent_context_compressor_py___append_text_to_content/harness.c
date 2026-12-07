/* gate: _append_text_to_content */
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

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_append_text_to_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *content = json_obj_get(fx, "content");
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL) ? (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL) : "";
            int prepend = (json_obj_get(fx, "prepend") && json_obj_get(fx, "prepend")->type == JSON_BOOL && json_obj_get(fx, "prepend")->bool_val ? 1 : 0);
            pack[0] = '\0';
            if (!content || content->type == JSON_NULL) {
                snprintf(pack, sizeof(pack), "%s", text);
            } else if (content->type == JSON_ARRAY) {
                /* parts rendered type:text joined ","; text block inserted front/back */
                char acc[4096] = "";
                if (prepend) {
                    snprintf(acc, sizeof(acc), "text:%s", text);
                }
                for (size_t i = 0; i < content->c.count; i++) {
                    json_t *part = content->c.items[i];
                    char piece[1024];
                    if (part && part->type == JSON_OBJECT) {
                        json_t *tv = json_obj_get(part, "type");
                        json_t *xv = json_obj_get(part, "text");
                        const char *pt = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
                        char xb[512];
                        gw_render_val(xb, sizeof(xb), xv);
                        snprintf(piece, sizeof(piece), "%s:%s", pt, xb);
                    } else {
                        char xb[512];
                        gw_render_val(xb, sizeof(xb), part);
                        snprintf(piece, sizeof(piece), "other:%s", xb);
                    }
                    if (*acc) strncat(acc, ",", sizeof(acc) - strlen(acc) - 1);
                    strncat(acc, piece, sizeof(acc) - strlen(acc) - 1);
                }
                if (!prepend) {
                    if (*acc) strncat(acc, ",", sizeof(acc) - strlen(acc) - 1);
                    strncat(acc, "text:", sizeof(acc) - strlen(acc) - 1);
                    strncat(acc, text, sizeof(acc) - strlen(acc) - 1);
                }
                snprintf(pack, sizeof(pack), "%s", acc);
            } else {
                char rendered[2048];
                gw_render_val(rendered, sizeof(rendered), content);
                if (prepend) snprintf(pack, sizeof(pack), "%s%s", text, rendered);
                else snprintf(pack, sizeof(pack), "%s%s", rendered, text);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_append_text_to_content");
    }
    return 0;
}
