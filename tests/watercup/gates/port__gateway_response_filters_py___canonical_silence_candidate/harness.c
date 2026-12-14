/* gate: port__gateway_response_filters_py___canonical_silence_candidate
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_canonical_silence_candidate" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/response_filters.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char * cli_gateway_response_filters__canonical_silence_candidate(const char *text);

/* Fixtures travel through Windows argv, which mangles non-ASCII bytes; a JSON-quoted fixture with \uXXXX
 * escapes arrives as ASCII and json_parse turns it into real UTF-8, so Unicode whitespace is testable. */
static const char *fixture_text(const char *raw, json_t **hold) {
    *hold = NULL;
    if (!raw || raw[0] != '"') return raw;
    json_t *j = json_parse(raw, NULL);
    if (j && j->type == JSON_STRING && j->str_val) { *hold = j; return j->str_val; }
    if (j) json_free(j);
    return raw;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _canonical_silence_candidate <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_canonical_silence_candidate");
        json_t *hold = NULL;
        const char *arg = (strcmp(argv[i], "NULL") == 0) ? NULL : fixture_text(argv[i], &hold);
        char *r = cli_gateway_response_filters__canonical_silence_candidate(arg);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_canonical_silence_candidate");
    }
    return 0;
}
