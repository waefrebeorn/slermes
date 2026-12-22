/* gate: real__agent_context_compressor_py___is_context_summary_message (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_is_context_summary_message(const json_t *message);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_is_context_summary_message");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    int r = cc_is_context_summary_message(fx);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_is_context_summary_message");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
