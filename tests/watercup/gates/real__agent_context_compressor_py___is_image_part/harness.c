/* gate: _is_image_part */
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
        WCUP_BEGIN("_is_image_part");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *t = (json_obj_get(fx, "type") && json_obj_get(fx, "type")->type == JSON_STRING ? json_obj_get(fx, "type")->str_val : NULL);
            int is_img = t && (strcmp(t, "image") == 0 || strcmp(t, "image_url") == 0 || strcmp(t, "input_image") == 0);
            snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "is_dict") && json_obj_get(fx, "is_dict")->type == JSON_BOOL && json_obj_get(fx, "is_dict")->bool_val ? 1 : 0) && is_img ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_image_part");
    }
    return 0;
}
