/* gate: cc_tool_content_has_images (wired)
 * Fixture handling per-gate; calls cc_tool_content_has_images. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_tool_content_has_images(const json_t *content);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_tool_content_has_images");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *c = fx ? json_obj_get(fx, "content") : NULL;
    int r = cc_tool_content_has_images(c);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_tool_content_has_images");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
