/* gate: cache_media_bytes_async */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_media_core(int magic_ok_image, const char *ext_in, const char *mime_in, const char *default_kind, const char *filename, const char *uuid12, const char *dir_image, const char *dir_video, const char *dir_audio, const char *dir_doc, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_media_bytes_async");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cm[4096];
        gw_cache_media_core((json_obj_get(fx, "magic_ok") && json_obj_get(fx, "magic_ok")->type == JSON_BOOL && json_obj_get(fx, "magic_ok")->bool_val ? 1 : 0), (json_obj_get(fx, "ext_in") && json_obj_get(fx, "ext_in")->type == JSON_STRING ? json_obj_get(fx, "ext_in")->str_val : NULL), (json_obj_get(fx, "mime") && json_obj_get(fx, "mime")->type == JSON_STRING ? json_obj_get(fx, "mime")->str_val : NULL), (json_obj_get(fx, "default_kind") && json_obj_get(fx, "default_kind")->type == JSON_STRING ? json_obj_get(fx, "default_kind")->str_val : NULL), (json_obj_get(fx, "filename") && json_obj_get(fx, "filename")->type == JSON_STRING ? json_obj_get(fx, "filename")->str_val : NULL), "0123456789ab", "ROOT/images", "ROOT/video", "ROOT/audio", "ROOT/documents", cm, sizeof(cm));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", cm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_media_bytes_async");
    }
    return 0;
}
