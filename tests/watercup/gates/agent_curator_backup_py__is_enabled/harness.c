/* gate: agent_curator_backup_py__is_enabled
 * Wired harness (was a traced copy passing argv as config).
 * Fixture {"config": {...}}: serializes the section dict and
 * passes it as JSON to cub_is_enabled (absent -> "{}"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool cub_is_enabled(const char *config_json);

static void run_one(const char *arg) {
    WCUP_BEGIN("cub_is_enabled");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    char *text = NULL;
    if (cfg && cfg->type == JSON_OBJECT) text = json_serialize(cfg);
    if (!text) text = strdup("{}");
    bool result = cub_is_enabled(text);
    WCUP_VALSTR(result ? "true" : "false");
    free(text);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cub_is_enabled");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cub_is_enabled <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
