/* gate: real__agent_context_compressor_py___get_tool_call_id (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_get_tool_call_id_by_tc2(const json_t *tc);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_get_tool_call_id_by_tc2");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = cc_get_tool_call_id_by_tc2(fx);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_get_tool_call_id_by_tc2");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
