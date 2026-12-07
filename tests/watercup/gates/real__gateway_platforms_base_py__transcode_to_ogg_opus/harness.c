/* gate: transcode_to_ogg_opus */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_transcode_core(int ffmpeg_found, int rc, int size_positive, const char *output_path, const char *mkstemp_path, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("transcode_to_ogg_opus");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tc[1024];
        gw_transcode_core((json_obj_get(fx, "ffmpeg_found") && json_obj_get(fx, "ffmpeg_found")->type == JSON_BOOL && json_obj_get(fx, "ffmpeg_found")->bool_val ? 1 : 0), (int)(json_obj_get(fx, "rc") && json_obj_get(fx, "rc")->type == JSON_NUMBER ? json_obj_get(fx, "rc")->num_val : 0.0), (json_obj_get(fx, "size_positive") && json_obj_get(fx, "size_positive")->type == JSON_BOOL && json_obj_get(fx, "size_positive")->bool_val ? 1 : 0), (json_obj_get(fx, "output_token") && json_obj_get(fx, "output_token")->type == JSON_STRING ? json_obj_get(fx, "output_token")->str_val : NULL), (json_obj_get(fx, "mkstemp_token") && json_obj_get(fx, "mkstemp_token")->type == JSON_STRING ? json_obj_get(fx, "mkstemp_token")->str_val : NULL), tc, sizeof(tc));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", tc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("transcode_to_ogg_opus");
    }
    return 0;
}
