/* gate: render_message_event */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_render_event_core(const char *kind, const char *text, int final_flag, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("render_message_event");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char re_[1024];
        gw_render_event_core((json_obj_get(fx, "kind") && json_obj_get(fx, "kind")->type == JSON_STRING ? json_obj_get(fx, "kind")->str_val : NULL), (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), (json_obj_get(fx, "final_flag") && json_obj_get(fx, "final_flag")->type == JSON_BOOL && json_obj_get(fx, "final_flag")->bool_val ? 1 : 0), re_, sizeof(re_));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", re_);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("render_message_event");
    }
    return 0;
}
