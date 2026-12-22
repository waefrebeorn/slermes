/* gate: real__agent_context_compressor_py___reasoning_details_text_chars (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_reasoning_details_text_chars(const json_t *value);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_reasoning_details_text_chars");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    int r = cc_reasoning_details_text_chars(v);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_reasoning_details_text_chars");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
