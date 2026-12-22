/* gate: cc_image_part_label (wired)
 * Fixture handling per-gate; calls cc_image_part_label. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_image_part_label(const json_t *part);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_image_part_label");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = cc_image_part_label(fx);
    WCUP_VALSTR(r ? r : "[image]");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_image_part_label");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
