/* gate: _tool_content_has_images */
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
        WCUP_BEGIN("_tool_content_has_images");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *content = json_obj_get(fx, "content");
            int has = 0;
            json_t *parts = content;
            if (content && content->type == JSON_OBJECT) {
                json_t *mm = json_obj_get(content, "_multimodal");
                if (mm && mm->type == JSON_BOOL && mm->bool_val) parts = json_obj_get(content, "content");
            }
            if (parts && parts->type == JSON_ARRAY)
                for (size_t i = 0; i < parts->c.count && !has; i++) {
                    json_t *part = parts->c.items[i];
                    if (!part || part->type != JSON_OBJECT) continue;
                    json_t *tv = json_obj_get(part, "type");
                    if (tv && tv->type == JSON_STRING &&
                        (!strcmp(tv->str_val, "image_url") || !strcmp(tv->str_val, "input_image") || !strcmp(tv->str_val, "image")))
                        has = 1;
                }
            snprintf(pack, sizeof(pack), "%d", has);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_tool_content_has_images");
    }
    return 0;
}
