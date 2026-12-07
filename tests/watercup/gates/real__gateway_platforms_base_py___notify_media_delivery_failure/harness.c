/* gate: _notify_media_delivery_failure */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_notify_failure_core(const char *platform_value, const char *media_path, int is_voice, int emit_kind, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_notify_media_delivery_failure");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char nf[1024];
        gw_notify_failure_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "media_path") && json_obj_get(fx, "media_path")->type == JSON_STRING ? json_obj_get(fx, "media_path")->str_val : NULL), (json_obj_get(fx, "is_voice") && json_obj_get(fx, "is_voice")->type == JSON_BOOL && json_obj_get(fx, "is_voice")->bool_val ? 1 : 0),
            json_obj_get(fx, "emit_kind") && json_obj_get(fx, "emit_kind")->type == JSON_NUMBER ? (int)json_obj_get(fx, "emit_kind")->num_val : 0,
            nf, sizeof(nf));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", nf);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_notify_media_delivery_failure");
    }
    return 0;
}
