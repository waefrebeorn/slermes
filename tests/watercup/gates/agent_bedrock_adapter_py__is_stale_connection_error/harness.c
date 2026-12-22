/* gate: agent_bedrock_adapter_py__is_stale_connection_error (wired)
 * Calls bedrock_is_stale_connection_error on fixture exc dict. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int bedrock_is_stale_connection_error(const json_t *exc);

static void run_one(const char *arg) {
    WCUP_BEGIN("bedrock_is_stale_connection_error");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    int r = bedrock_is_stale_connection_error(fx);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("bedrock_is_stale_connection_error");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
