/* gate: agent_credential_pool_py___next_priority (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern long cpl_next_priority_json(const json_t *entries);

static void run_one(const char *arg) {
    WCUP_BEGIN("cpl_next_priority_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *entries = fx ? json_obj_get(fx, "entries") : NULL;
    long r = cpl_next_priority_json(entries);
    char buf[32];
    snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cpl_next_priority_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
