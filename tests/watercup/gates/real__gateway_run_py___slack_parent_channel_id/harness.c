/* gate: _slack_parent_channel_id */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_slack_parent_core(const char *chat_id, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_slack_parent_channel_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sp[256];
        gw_slack_parent_core((json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL), sp, sizeof(sp));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", sp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_slack_parent_channel_id");
    }
    return 0;
}
