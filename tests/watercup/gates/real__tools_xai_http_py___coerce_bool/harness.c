/* gate: real__tools_xai_http_py___coerce_bool
 * Wired harness (was a GAP sentinel; the port exists as
 * video_generation_tool_coerce_bool in
 * src/tools/video_generation_tool.c, and the fn lives in
 * tools/video_generation_tool.py -- tools/xai_http.py is gone).
 * Fixture is a JSON value; renders Python str() of the result.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int video_generation_tool_coerce_bool(const json_t *value, int *out);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _coerce_bool <json-value>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_bool");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        int out = 0;
        int ok = v ? video_generation_tool_coerce_bool(v, &out) : 0;
        WCUP_VALSTR(ok ? (out ? "True" : "False") : "");
        free(err);
        if (v) json_free(v);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_bool");
    }
    return 0;
}
