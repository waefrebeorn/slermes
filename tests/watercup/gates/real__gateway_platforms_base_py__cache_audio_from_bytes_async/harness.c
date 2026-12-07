/* gate: cache_audio_from_bytes_async */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_name_core(const char *dir_token, const char *prefix, const char *uuid12, const char *ext, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_audio_from_bytes_async");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ca[1024];
        gw_cache_name_core("ROOT/audio", "audio", "0123456789ab", (json_obj_get(fx, "sniff_ext") && json_obj_get(fx, "sniff_ext")->type == JSON_STRING ? json_obj_get(fx, "sniff_ext")->str_val : NULL), ca, sizeof(ca));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", ca);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_audio_from_bytes_async");
    }
    return 0;
}
