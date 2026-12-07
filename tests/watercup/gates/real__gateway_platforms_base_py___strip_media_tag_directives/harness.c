/* gate: _strip_media_tag_directives */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_strip_tag_directives_core(const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_media_tag_directives");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char st[16384];
        gw_strip_tag_directives_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), st, sizeof(st));
        char pack[16384];
        {
            json_t *tv = json_obj_get(fx, "text");
            if (!tv || tv->type == JSON_NULL) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "%s", st);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_media_tag_directives");
    }
    return 0;
}
