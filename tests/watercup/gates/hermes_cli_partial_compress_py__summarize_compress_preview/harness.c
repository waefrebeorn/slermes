/* gate: hermes_cli_partial_compress_py__summarize_compress_preview — json-typed port
 * (const json_t *in, const cg1_io *io, json_t *state, cg1_exc *e) -> json object.
 * The fixture is a JSON object keyed by the Python parameter names; the harness builds
 * the port input from it and cups the returned object with json_dumps_default (json.dumps
 * default separators + ensure_ascii, matching the twin's norm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *hermes_cli_partial_compress_summarize_compress_preview(const json_t *in, const void *io, json_t *state, const void *e);

static void trace_one(const char *input) {
    WCUP_BEGIN("hermes_cli_partial_compress_summarize_compress_preview");
    char *err = NULL;
    json_t *in = json_parse(input, &err);
    if (!in) {
        WCUP_VALSTR(err ? err : "parse error");
        free(err);
    } else {
        json_t *out = hermes_cli_partial_compress_summarize_compress_preview(in, NULL, NULL, NULL);
        char *s = out ? json_dumps_default(out) : strdup("null");
        WCUP_VALSTR(s);
        free(s);
        json_free(in);
        json_free(out);
        free(err);
    }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_partial_compress_summarize_compress_preview");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_partial_compress_summarize_compress_preview <json-object-input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}