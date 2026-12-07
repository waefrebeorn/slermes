/* gate: _strip_historical_media */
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
        WCUP_BEGIN("_strip_historical_media");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *spared = json_obj_get(fx, "spared");
            int n = (msgs && msgs->type == JSON_ARRAY) ? (int)msgs->c.count : 0;
            /* newest image-bearing user index (anchor) */
            int anchor = -1;
            int newest_tool_img = -1;
            for (int i = 0; i < n; i++) {
                json_t *m = msgs->c.items[i];
                if (!m || m->type != JSON_OBJECT) continue;
                json_t *role = json_obj_get(m, "role");
                json_t *content = json_obj_get(m, "content");
                int has_img = 0;
                if (content && content->type == JSON_ARRAY)
                    for (size_t j = 0; j < content->c.count; j++)
                        if (gw_is_image_part(content->c.items[j])) has_img = 1;
                if (has_img && role && role->type == JSON_STRING && strcmp(role->str_val, "user") == 0) anchor = i;
                if (has_img && role && role->type == JSON_STRING && strcmp(role->str_val, "tool") == 0) newest_tool_img = i;
            }
            for (int i = 0; i < n; i++) {
                if (i) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                json_t *m = msgs->c.items[i];
                json_t *role = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "role") : NULL;
                json_t *content = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "content") : NULL;
                int is_spared = 0;
                if (spared && spared->type == JSON_ARRAY)
                    for (size_t j = 0; j < spared->c.count; j++) {
                        json_t *sv = spared->c.items[j];
                        if (sv && sv->type == JSON_NUMBER && (long long)sv->num_val == i) is_spared = 1;
                    }
                const char *rs = (role && role->type == JSON_STRING) ? role->str_val : "";
                strncat(pack, rs, sizeof(pack) - strlen(pack) - 1);
                strncat(pack, ":", sizeof(pack) - strlen(pack) - 1);
                if (content && content->type == JSON_ARRAY) {
                    for (size_t j = 0; j < content->c.count; j++) {
                        json_t *part = content->c.items[j];
                        if (j) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        int img = gw_is_image_part(part);
                        int strip = 0;
                        if (img && !is_spared) {
                            if (!strcmp(rs, "user") && i < anchor) strip = 1;
                            if (!strcmp(rs, "tool") && i != newest_tool_img) strip = 1;
                        }
                        if (strip) {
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
                } else {
                    char xb[512];
                    gw_render_val(xb, sizeof(xb), content);
                    strncat(pack, xb, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_historical_media");
    }
    return 0;
}
