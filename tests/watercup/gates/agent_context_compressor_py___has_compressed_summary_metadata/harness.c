/* gate: agent_context_compressor_py___has_compressed_summary_metadata
 * Wired harness (was a traced copy calling a tab-packed
 * generator symbol). Calls cc_has_compressed_summary_metadata
 * on the fixture message node. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_has_compressed_summary_metadata(const json_t *message);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_has_compressed_summary_metadata");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *msg = fx ? json_obj_get(fx, "message") : NULL;
    int r = cc_has_compressed_summary_metadata(msg);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_has_compressed_summary_metadata");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_has_compressed_summary_metadata <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
