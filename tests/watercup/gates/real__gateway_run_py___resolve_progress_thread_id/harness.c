/* gate: _resolve_progress_thread_id */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_resolve_progress_thread_id(const char *platform, const char *source_thread_id, const char *event_message_id, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_progress_thread_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pt_[512];
        gw_resolve_progress_thread_id((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "source") && json_obj_get(fx, "source")->type == JSON_STRING ? json_obj_get(fx, "source")->str_val : NULL), (json_obj_get(fx, "event") && json_obj_get(fx, "event")->type == JSON_STRING ? json_obj_get(fx, "event")->str_val : NULL), pt_, sizeof(pt_));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", pt_);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_progress_thread_id");
    }
    return 0;
}
