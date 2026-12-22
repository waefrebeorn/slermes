/* gate: agent_image_gen_registry_py__register_provider (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *igr_register_decide(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("igr_register_decide");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = igr_register_decide(fx);
    WCUP_VALSTR(r ? r : "");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("igr_register_decide");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
