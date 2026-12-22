/* gate: port__tools_skills_hub_py___normalize_bundle_path
 * WIRED TO THE PORT. The old harness called a different symbol (hub_normalize_bundle_path,
 * a bool + out-buffer shape) and cupped its true/false, so the port never ran. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *skills_hub_normalize_bundle_path(const char *path_value);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *v = json_node_is_string(fx) ? json_node_get_string(fx) : "";
        WCUP_BEGIN("normalize_bundle_path");
        char *r = skills_hub_normalize_bundle_path(v);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("normalize_bundle_path");
        if (fx) json_free(fx);
        free(err);
    }
    return 0;
}
