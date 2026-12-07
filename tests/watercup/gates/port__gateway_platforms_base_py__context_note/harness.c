/* gate: context_note */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_context_note_core(const char *kind, const char *display_name, const char *path_token, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("context_note");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cn[1024];
        gw_context_note_core((json_obj_get(fx, "kind") && json_obj_get(fx, "kind")->type == JSON_STRING ? json_obj_get(fx, "kind")->str_val : NULL), (json_obj_get(fx, "display_name") && json_obj_get(fx, "display_name")->type == JSON_STRING ? json_obj_get(fx, "display_name")->str_val : NULL), (json_obj_get(fx, "path_token") && json_obj_get(fx, "path_token")->type == JSON_STRING ? json_obj_get(fx, "path_token")->str_val : NULL), cn, sizeof(cn));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", cn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("context_note");
    }
    return 0;
}
