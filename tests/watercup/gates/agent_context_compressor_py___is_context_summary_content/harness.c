/* gate: agent_context_compressor_py___is_context_summary_content
 * Wired harness (was a traced copy calling a const char*
 * generator symbol). Calls cc_is_context_summary_content on
 * the fixture content node (paraphrased=False arm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_is_context_summary_content(const json_t *content);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_is_context_summary_content");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *content = fx ? json_obj_get(fx, "content") : NULL;
    int r = cc_is_context_summary_content(content);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_is_context_summary_content");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_is_context_summary_content <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
