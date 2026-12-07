/* gate: _strip_images_from_content */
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
        WCUP_BEGIN("_strip_images_from_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *content = json_obj_get(fx, "content");
            int any_img = 0;
            if (content && content->type == JSON_ARRAY)
                for (size_t i = 0; i < content->c.count; i++)
                    if (gw_is_image_part(content->c.items[i])) any_img = 1;
            if (!content || content->type != JSON_ARRAY || !any_img) {
                if (content && content->type == JSON_ARRAY) {
                    for (size_t i = 0; i < content->c.count; i++) {
                        json_t *part = content->c.items[i];
                        if (i) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        if (part && part->type == JSON_OBJECT) {
                            json_t *tv = json_obj_get(part, "type");
                            json_t *xv = json_obj_get(part, "text");
                            char xb[512];
                            gw_render_val(xb, sizeof(xb), xv);
                            strncat(pack, (tv && tv->type == JSON_STRING) ? tv->str_val : "", sizeof(pack) - strlen(pack) - 1);
                            strncat(pack, ":", sizeof(pack) - strlen(pack) - 1);
                            strncat(pack, xb, sizeof(pack) - strlen(pack) - 1);
                        } else {
                            char xb[512];
                            gw_render_val(xb, sizeof(xb), part);
                            strncat(pack, "other:", sizeof(pack) - strlen(pack) - 1);
                            strncat(pack, xb, sizeof(pack) - strlen(pack) - 1);
                        }
                    }
                } else if (content && content->type == JSON_STRING) {
                    snprintf(pack, sizeof(pack), "%%s", content->str_val);
                } else {
                    snprintf(pack, sizeof(pack), "none");
                }
            } else {
                for (size_t i = 0; i < content->c.count; i++) {
                    json_t *part = content->c.items[i];
                    if (i) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    if (gw_is_image_part(part)) {
                        strncat(pack, "text:[Attached image \xe2\x80\x94 stripped after compression]", sizeof(pack) - strlen(pack) - 1);
                    } else if (part && part->type == JSON_OBJECT) {
                        json_t *tv = json_obj_get(part, "type");
                        json_t *xv = json_obj_get(part, "text");
                        char xb[512];
                        gw_render_val(xb, sizeof(xb), xv);
                        strncat(pack, (tv && tv->type == JSON_STRING) ? tv->str_val : "", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, ":", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, xb, sizeof(pack) - strlen(pack) - 1);
                    } else {
                        char xb[512];
                        gw_render_val(xb, sizeof(xb), part);
                        strncat(pack, "other:", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, xb, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_images_from_content");
    }
    return 0;
}
