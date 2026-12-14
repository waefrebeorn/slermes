/* gate: real__hermes_cli_config_py___greedy_literal_match
 * links the REAL C port: src/hermes_cli/config_gaps.c::greedy_literal_match
 *   (was `return strdup("")` -- a constant -- before this gate existed).
 * LIVE twin: hermes_cli/config.py::_greedy_literal_match
 *
 * Input argv: one fixture per arg, a JSON object {"container": <any>, "parts": [..]}.
 * Cup: the port's rendering -- a JSON array ["key", n] or null.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *greedy_literal_match(const char *container_json, const char *parts_json);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("greedy_literal_match");
        json_t *fx = json_parse(argv[i], NULL);
        char *c_text = NULL;
        char *p_text = NULL;
        if (fx && fx->type == JSON_OBJECT) {
            json_t *c = json_obj_get(fx, "container");
            if (c) c_text = json_dumps_default(c);
            json_t *p = json_obj_get(fx, "parts");
            if (p) p_text = json_dumps_default(p);
        }
        char *r = greedy_literal_match(c_text, p_text);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        if (c_text) free(c_text);
        if (p_text) free(p_text);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("greedy_literal_match");
    }
    return 0;
}
