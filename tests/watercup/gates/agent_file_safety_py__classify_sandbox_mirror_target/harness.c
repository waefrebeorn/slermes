/* gate: agent_file_safety_py__classify_sandbox_mirror_target (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "slermes_file_safety.h"

extern sandbox_mirror_info_t *classify_sandbox_mirror_target(const char *path);
extern void sandbox_mirror_info_free(sandbox_mirror_info_t *info);

static void run_one(const char *arg) {
    WCUP_BEGIN("classify_sandbox_mirror_target");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
    sandbox_mirror_info_t *info = classify_sandbox_mirror_target(path);
    WCUP_VALSTR(info ? (info->inner_path ? info->inner_path : "") : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("classify_sandbox_mirror_target");
    sandbox_mirror_info_free(info);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
