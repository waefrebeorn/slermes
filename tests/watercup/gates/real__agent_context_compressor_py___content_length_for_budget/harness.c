/* gate: real__agent_context_compressor_py___content_length_for_budget (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_content_length_for_budget(const json_t *raw_content);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_content_length_for_budget");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *c = fx ? json_obj_get(fx, "content") : NULL;
    int r = cc_content_length_for_budget(c);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_content_length_for_budget");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
