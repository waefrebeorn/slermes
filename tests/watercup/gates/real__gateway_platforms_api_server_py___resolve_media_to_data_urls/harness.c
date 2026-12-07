/* gate: _resolve_media_to_data_urls */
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
        WCUP_BEGIN("_resolve_media_to_data_urls");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[16384];
        {
            json_t *vv = json_obj_get(fx, "validate_ok");
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            int valid = vv && vv->type == JSON_BOOL && vv->bool_val;
            int is_img = (json_obj_get(fx, "is_image_ext") && json_obj_get(fx, "is_image_ext")->type == JSON_BOOL && json_obj_get(fx, "is_image_ext")->bool_val ? 1 : 0);
            char b64buf[8192];
            const char *b64 = (json_obj_get(fx, "expected_b64") && json_obj_get(fx, "expected_b64")->type == JSON_STRING ? json_obj_get(fx, "expected_b64")->str_val : NULL);
            if (!text || !strstr(text, "MEDIA:")) {
                snprintf(pack, sizeof(pack), "%s", text ? text : "");
            } else if (valid && is_img && (json_obj_get(fx, "size_ok") && json_obj_get(fx, "size_ok")->type == JSON_BOOL && json_obj_get(fx, "size_ok")->bool_val ? 1 : 0)) {
                /* replace MEDIA:<path token> with data url */
                const char *mp = strstr(text, "MEDIA:");
                char before[4096];
                size_t bl = mp - text;
                if (bl >= sizeof(before)) bl = sizeof(before) - 1;
                memcpy(before, text, bl);
                before[bl] = '\0';
                const char *tok = mp + 6;
                const char *end = tok;
                while (*end && !isspace((unsigned char)*end)) end++;
                snprintf(b64buf, sizeof(b64buf), "%s", b64 ? b64 : "");
                snprintf(pack, sizeof(pack), "%s![image](data:image/png;base64,%s)%s", before, b64buf, end);
            } else {
                snprintf(pack, sizeof(pack), "%s", text);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_media_to_data_urls");
    }
    return 0;
}
