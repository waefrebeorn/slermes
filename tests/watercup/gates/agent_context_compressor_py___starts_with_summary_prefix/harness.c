/* gate: agent_context_compressor_py___starts_with_summary_prefix
 * Wired harness (was a traced copy calling a nonexistent
 * symbol name). Port cc_starts_with_summary_prefix(text)
 * mirrors the Python default paraphrased=False arm; the
 * paraphrased arm is unmeasurable through the port signature. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_starts_with_summary_prefix(const char *text);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_starts_with_summary_prefix");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    int r = cc_starts_with_summary_prefix(text);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_starts_with_summary_prefix");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_starts_with_summary_prefix <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
