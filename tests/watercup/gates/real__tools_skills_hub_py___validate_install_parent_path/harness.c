/* gate: real__tools_skills_hub_py___validate_install_parent_path -- calls the port with the fixture's JSON string value. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *_validate_install_parent_path(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *v = json_node_is_string(fx) ? json_node_get_string(fx) : "";
        WCUP_BEGIN("_validate_install_parent_path");
        char *r = _validate_install_parent_path(v);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_validate_install_parent_path");
        if (fx) json_free(fx);
        free(err);
    }
    return 0;
}
