/* gate: render_notice_line */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_render_notice_core(const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("render_notice_line");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rn[4096];
        int has_notice = (json_obj_get(fx, "has_notice") && json_obj_get(fx, "has_notice")->type == JSON_BOOL && json_obj_get(fx, "has_notice")->bool_val) ? 1 : 0;
        gw_render_notice_core(has_notice && json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL, rn, sizeof(rn));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("render_notice_line");
    }
    return 0;
}
