/* gate: real__agent_context_compressor_py___redact_compaction_text
 * Wired harness (was template fake: pack echoed fixture text).
 * Calls cc_redact_compaction_text (force redact variant). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_redact_compaction_text(const char *text);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_redact_compaction_text");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    char *r = cc_redact_compaction_text(text);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_redact_compaction_text");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_redact_compaction_text <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
