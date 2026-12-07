/* gate: _extract_tool_call_name_and_args */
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
        WCUP_BEGIN("_extract_tool_call_name_and_args");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *tc = json_obj_get(fx, "tool_call");
            json_t *fn = (tc && tc->type == JSON_OBJECT) ? json_obj_get(tc, "function") : NULL;
            const char *name = "unknown";
            char args_buf[2048] = "";
            if (fn && fn->type == JSON_OBJECT) {
                json_t *nv = json_obj_get(fn, "name");
                if (nv && nv->type == JSON_STRING && *nv->str_val) name = nv->str_val;
                json_t *av = json_obj_get(fn, "arguments");
                if (av && av->type == JSON_STRING) snprintf(args_buf, sizeof(args_buf), "%%s", av->str_val);
                else if (av && av->type == JSON_OBJECT) {
                    strncat(args_buf, "{", sizeof(args_buf) - strlen(args_buf) - 1);
                    for (size_t i = 0; i < av->c.count; i++) {
                        json_t *v = av->c.items[i];
                        if (i) strncat(args_buf, ", ", sizeof(args_buf) - strlen(args_buf) - 1);
                        strncat(args_buf, "'", sizeof(args_buf) - strlen(args_buf) - 1);
                        strncat(args_buf, av->c.keys[i], sizeof(args_buf) - strlen(args_buf) - 1);
                        strncat(args_buf, "': ", sizeof(args_buf) - strlen(args_buf) - 1);
                        if (v->type == JSON_STRING) {
                            strncat(args_buf, "'", sizeof(args_buf) - strlen(args_buf) - 1);
                            strncat(args_buf, v->str_val, sizeof(args_buf) - strlen(args_buf) - 1);
                            strncat(args_buf, "'", sizeof(args_buf) - strlen(args_buf) - 1);
                        } else {
                            char xb[256];
                            gw_render_val(xb, sizeof(xb), v);
                            strncat(args_buf, xb, sizeof(args_buf) - strlen(args_buf) - 1);
                        }
                    }
                    strncat(args_buf, "}", sizeof(args_buf) - strlen(args_buf) - 1);
                }
            }
            snprintf(pack, sizeof(pack), "%%s|%%s", name, args_buf);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_tool_call_name_and_args");
    }
    return 0;
}
