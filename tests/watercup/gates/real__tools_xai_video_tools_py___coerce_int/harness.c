/* gate: real__tools_xai_video_tools_py___coerce_int
 * Wired harness (was a GAP sentinel; the port exists as
 * video_generation_tool_coerce_int in
 * src/tools/video_generation_tool.c, and the fn lives in
 * tools/video_generation_tool.py).
 * Fixture is a JSON value; renders Python str() of the result.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int video_generation_tool_coerce_int(const json_t *value, int *out);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _coerce_int <json-value>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_int");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        int out = 0;
        int ok = v ? video_generation_tool_coerce_int(v, &out) : 0;
        char buf[64];
        if (ok) snprintf(buf, sizeof(buf), "%d", out);
        else buf[0] = '\0';
        WCUP_VALSTR(buf);
        free(err);
        if (v) json_free(v);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_int");
    }
    return 0;
}
