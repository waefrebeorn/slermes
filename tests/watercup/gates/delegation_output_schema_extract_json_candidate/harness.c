/* gate: delegation_output_schema_extract_json_candidate
 * WIRED TO THE REAL PORT. The old harness externd extract_json_candidate, a symbol that is
 * not the port (it returned JSON-escaped text: {\"a\": 1} instead of {"a": 1}). The port is
 * delegation_extract_json_candidate in src/tools/delegate_tool.c and returns the raw span. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *delegation_extract_json_candidate(const char *text);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *v = json_node_is_string(fx) ? json_node_get_string(fx) : "";
        WCUP_BEGIN("extract_json_candidate");
        char *r = delegation_extract_json_candidate(v);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("extract_json_candidate");
        if (fx) json_free(fx);
        free(err);
    }
    return 0;
}
