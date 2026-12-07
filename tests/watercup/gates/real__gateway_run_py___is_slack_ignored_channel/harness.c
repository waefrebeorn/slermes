/* gate: _is_slack_ignored_channel */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_slack_ignored_core(const char *parent, const json_t *ignored);
extern void gw_slack_parent_core(const char *chat_id, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_slack_ignored_channel");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char par[256];
        gw_slack_parent_core(json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL, par, sizeof(par));
        int r = gw_slack_ignored_core(par, json_obj_get(fx, "ignored"));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_slack_ignored_channel");
    }
    return 0;
}
