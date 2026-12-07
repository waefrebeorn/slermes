/* gate: prepare_tts_text */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_prepare_tts_fallback_core(const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("prepare_tts_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pt[8192];
        gw_prepare_tts_fallback_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), pt, sizeof(pt));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", pt);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("prepare_tts_text");
    }
    return 0;
}
