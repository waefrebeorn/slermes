/* gate: _should_auto_tts_for_chat */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_auto_tts_chat_core(int in_enabled, int in_disabled, int default_on);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_should_auto_tts_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", gw_auto_tts_chat_core((json_obj_get(fx, "in_enabled") && json_obj_get(fx, "in_enabled")->type == JSON_BOOL && json_obj_get(fx, "in_enabled")->bool_val ? 1 : 0), (json_obj_get(fx, "in_disabled") && json_obj_get(fx, "in_disabled")->type == JSON_BOOL && json_obj_get(fx, "in_disabled")->bool_val ? 1 : 0), (json_obj_get(fx, "default_on") && json_obj_get(fx, "default_on")->type == JSON_BOOL && json_obj_get(fx, "default_on")->bool_val ? 1 : 0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_should_auto_tts_for_chat");
    }
    return 0;
}
