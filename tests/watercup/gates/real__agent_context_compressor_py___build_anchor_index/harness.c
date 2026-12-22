/* gate: real__agent_context_compressor_py___build_anchor_index — cc_build_anchor_index, real fixtures.
 *
 * The harness was a GAP SENTINEL: it returned the function NAME for every input, so the gate could only ever
 * report a constant cup (it was reporting FAP against live Python) while a real, working port sat in
 * src/agent/context_compressor_pure.c. The fixture is a JSON array of turns; both sides parse it identically.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_build_anchor_index(json_t *turns);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_build_anchor_index <turns-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *turns = json_parse(argv[i], NULL);
        WCUP_BEGIN("cc_build_anchor_index");
        char *r = cc_build_anchor_index(turns);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cc_build_anchor_index");
        free(r);
        json_free(turns);
    }
    return 0;
}
