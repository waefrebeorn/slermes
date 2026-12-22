/* gate: real__agent_model_metadata_py___model_id_matches
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/model_metadata_llamacpp.c::model_id_matches.
 *
 * Python: candidate_id == lookup_model, or (when the candidate carries a "/")
 * its LAST slash segment equals lookup_model. LM Studio native ids are
 * "publisher/slug", so this is what lets a configured bare name find them.
 * Fixture: {"candidate_id": ..., "lookup_model": ...}.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern int model_id_matches(const char *candidate, const char *lookup);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _model_id_matches <case-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_id_matches");
        json_t *c = json_parse(argv[i], NULL);
        const char *cand = c ? json_get_str(c, "candidate_id", "") : "";
        const char *look = c ? json_get_str(c, "lookup_model", "") : "";
        int r = model_id_matches(cand, look);
        WCUP_VALSTR(r ? "true" : "false");
        if (c) json_free(c);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_model_id_matches");
    }
    return 0;
}
