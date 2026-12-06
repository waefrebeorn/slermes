/* gate: real__hermes_cli_config_py___phantom_sibling
 * Fixtures "CONT_JSON|PART"; pack the sibling key or "none". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int config_py_phantom_sibling(const json_t *container, const char *part, char *out, size_t cap);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_phantom_sibling");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *cont = NULL;
        if (bar) {
            char *cs = strndup(fix, (size_t)(bar - fix));
            cont = json_parse(cs, &err);
            free(cs);
        }
        char out[1024];
        out[0] = '\0';
        int found = (cont && bar) ? config_py_phantom_sibling(cont, bar + 1, out, sizeof(out)) : 0;
        WCUP_VALSTR(found ? out : "none");
        if (cont) json_free(cont);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_phantom_sibling");
    }
    return 0;
}
