/* gate: kanban_stop (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *ks_tool_call_name(const json_t *tc);

static void run_one(const char *arg) {
    WCUP_BEGIN("ks_tool_call_name");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = ks_tool_call_name(fx ? json_obj_get(fx, "tc") : NULL);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ks_tool_call_name");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
