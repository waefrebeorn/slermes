/* gate: real__agent_context_compressor_py___template_visible_role
 * Wired harness (was template fake). Calls
 * cc_template_visible_role; renders role string or "None". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

extern const char *cc_template_visible_role(const json_t *message);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_template_visible_role");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *r = cc_template_visible_role(fx);
    WCUP_VALSTR(r ? r : "None");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_template_visible_role");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
