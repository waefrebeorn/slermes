/* gate: _strip_media_directives */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_strip_media_core(const char *text, int extensionless_valid, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_media_directives");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sm[8192];
        gw_strip_media_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), (json_obj_get(fx, "extensionless_valid") && json_obj_get(fx, "extensionless_valid")->type == JSON_BOOL && json_obj_get(fx, "extensionless_valid")->bool_val ? 1 : 0), sm, sizeof(sm));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", sm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_media_directives");
    }
    return 0;
}
