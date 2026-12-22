/* gate: agent_credential_pool_py__entry_id_for_api_key (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cp_entry_id_for_api_key(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("cp_entry_id_for_api_key");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = cp_entry_id_for_api_key(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cp_entry_id_for_api_key");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
