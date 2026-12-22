/* gate: prefix fn (cc_strip_summary_prefix or cc_with_summary_prefix
 * via FN macro baked per-gate by twin/harness pair). Fixture
 * {"text": ...}; renders the returned string. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

#ifndef GATE_FN
#define GATE_FN cc_strip_summary_prefix
#endif
#ifndef GATE_LABEL
#define GATE_LABEL "cc_strip_summary_prefix"
#endif

extern char *GATE_FN(const char *summary);

static void run_one(const char *arg) {
    WCUP_BEGIN(GATE_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    char *r = GATE_FN(text);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(GATE_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
