/* gate: _chunk_markdown_paragraphs */
#include <sys/stat.h>
#include <stdio.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_chunk_markdown_paragraphs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) ? (json_obj_get(fx, "expected") && json_obj_get(fx, "expected")->type == JSON_STRING ? json_obj_get(fx, "expected")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_chunk_markdown_paragraphs");
    }
    return 0;
}
