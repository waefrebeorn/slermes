/* gate: _build_document_context_note */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_build_document_context_note_ex(const char *display_name, const char *agent_path, const char *mtype, int content_inlined, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_document_context_note");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char dn[8192];
        gw_build_document_context_note_ex((json_obj_get(fx, "name") && json_obj_get(fx, "name")->type == JSON_STRING ? json_obj_get(fx, "name")->str_val : NULL), (json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL), (json_obj_get(fx, "mtype") && json_obj_get(fx, "mtype")->type == JSON_STRING ? json_obj_get(fx, "mtype")->str_val : NULL),
            json_obj_get(fx, "inlined") && json_obj_get(fx, "inlined")->type == JSON_BOOL && json_obj_get(fx, "inlined")->bool_val ? 1 : 0,
            dn, sizeof(dn));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", dn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_document_context_note");
    }
    return 0;
}
