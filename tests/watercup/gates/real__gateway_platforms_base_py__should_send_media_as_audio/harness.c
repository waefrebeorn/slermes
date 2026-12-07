/* gate: should_send_media_as_audio */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_should_audio_core(const char *platform_value, const char *ext, int is_voice);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("should_send_media_as_audio");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_should_audio_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : NULL), (json_obj_get(fx, "is_voice") && json_obj_get(fx, "is_voice")->type == JSON_BOOL && json_obj_get(fx, "is_voice")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("should_send_media_as_audio");
    }
    return 0;
}
