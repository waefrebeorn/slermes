/* gate: real__hermes_cli_config_py___greedy_literal_match
 * Fixtures "CONT_JSON|PARTS_JSON"; pack "<key>|<n>" or "none|0". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int config_py_greedy_literal_match(const json_t *container, const json_t *parts, char *out, size_t cap);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_greedy_literal_match");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *cont = NULL, *parts = NULL;
        if (bar) {
            char *cs = strndup(fix, (size_t)(bar - fix));
            cont = json_parse(cs, &err);
            parts = json_parse(bar + 1, &err);
            free(cs);
        }
        char out[1024];
        out[0] = '\0';
        int n = (cont && parts) ? config_py_greedy_literal_match(cont, parts, out, sizeof(out)) : 0;
        char pack[1200];
        if (n > 0) snprintf(pack, sizeof(pack), "%s|%d", out, n);
        else snprintf(pack, sizeof(pack), "none|0");
        WCUP_VALSTR(pack);
        if (cont) json_free(cont);
        if (parts) json_free(parts);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_greedy_literal_match");
    }
    return 0;
}
