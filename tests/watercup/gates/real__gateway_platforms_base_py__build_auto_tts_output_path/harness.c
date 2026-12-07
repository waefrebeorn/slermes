/* gate: build_auto_tts_output_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_tts_path_core(int opus, const char *uuid12, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_auto_tts_output_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tp[1024];
        gw_tts_path_core((json_obj_get(fx, "opus") && json_obj_get(fx, "opus")->type == JSON_BOOL && json_obj_get(fx, "opus")->bool_val ? 1 : 0), "0123456789ab", tp, sizeof(tp));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", tp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_auto_tts_output_path");
    }
    return 0;
}
