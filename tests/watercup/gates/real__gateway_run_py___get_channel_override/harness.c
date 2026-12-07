/* gate: _get_channel_override */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_channel_override_core(const json_t *overrides, const char *chat_id, const char *thread_id, const char *parent_id, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_channel_override");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char co[4096];
        gw_channel_override_core(json_obj_get(fx, "overrides"),
            json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL,
            json_obj_get(fx, "thread_id") && json_obj_get(fx, "thread_id")->type == JSON_STRING ? json_obj_get(fx, "thread_id")->str_val : NULL,
            json_obj_get(fx, "parent_id") && json_obj_get(fx, "parent_id")->type == JSON_STRING ? json_obj_get(fx, "parent_id")->str_val : NULL,
            co, sizeof(co));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", co);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_channel_override");
    }
    return 0;
}
