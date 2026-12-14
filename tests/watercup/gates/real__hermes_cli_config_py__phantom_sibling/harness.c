/* gate: real__hermes_cli_config_py__phantom_sibling
 * links the REAL C port: src/hermes_cli/config_gaps.c::phantom_sibling, which delegates to
 * src/hermes_cli/config_py_pure.c::config_py_phantom_sibling (one implementation).
 *   (was `int phantom_sibling(const char *key) { return 0; }` -- always "no phantom" -- before this gate.)
 * LIVE twin: hermes_cli/config.py::_phantom_sibling
 *
 * Input argv: one fixture per arg, a JSON object {"container": <any>, "part": <str>}.
 * Cup: the shadowed literal key as JSON text, or null.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *phantom_sibling(const char *container_json, const char *part);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("phantom_sibling");
        json_t *fx = json_parse(argv[i], NULL);
        char *c_text = NULL;
        const char *part = NULL;
        char partbuf[256];
        if (fx && fx->type == JSON_OBJECT) {
            json_t *c = json_obj_get(fx, "container");
            if (c) c_text = json_dumps_default(c);
            json_t *p = json_obj_get(fx, "part");
            if (p && p->type == JSON_STRING && p->str_val) {
                snprintf(partbuf, sizeof partbuf, "%s", p->str_val);
                part = partbuf;
            }
        }
        char *r = phantom_sibling(c_text, part);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        if (c_text) free(c_text);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("phantom_sibling");
    }
    return 0;
}
