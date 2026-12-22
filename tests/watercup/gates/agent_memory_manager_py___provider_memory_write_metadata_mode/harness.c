/* gate: agent_memory_manager_py___provider_memory_write_metadata_mode (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern const char *mm_provider_metadata_mode_json(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("mm_provider_metadata_mode_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *r = mm_provider_metadata_mode_json(fx);
    WCUP_VALSTR(r ? r : "keyword");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("mm_provider_metadata_mode_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
