/* gate: _resolve_media_ext */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_resolve_media_ext(const char *filename, const char *mime_type);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_media_ext");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_resolve_media_ext((json_obj_get(fx, "filename") && json_obj_get(fx, "filename")->type == JSON_STRING ? json_obj_get(fx, "filename")->str_val : NULL), (json_obj_get(fx, "mime") && json_obj_get(fx, "mime")->type == JSON_STRING ? json_obj_get(fx, "mime")->str_val : NULL));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_media_ext");
    }
    return 0;
}
