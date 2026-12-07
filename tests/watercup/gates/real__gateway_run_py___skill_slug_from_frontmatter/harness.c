/* gate: _skill_slug_from_frontmatter */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_skill_slug_core(const char *content, char *slug_out, size_t slug_size, char *name_out, size_t name_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_skill_slug_from_frontmatter");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char slug[512], nm[512];
        gw_skill_slug_core((json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL), slug, sizeof(slug), nm, sizeof(nm));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%s", slug, nm);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_skill_slug_from_frontmatter");
    }
    return 0;
}
