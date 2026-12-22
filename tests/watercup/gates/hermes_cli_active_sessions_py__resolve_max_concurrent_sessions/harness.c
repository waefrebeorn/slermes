/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern long hermes_cli_active_sessions_resolve_max_json(const json_t *config);
static void run_one(const char *arg) {
    WCUP_BEGIN("hermes_cli_active_sessions_resolve_max_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    long r = hermes_cli_active_sessions_resolve_max_json(cfg);
    char buf[64];
    if (r < 0) snprintf(buf, sizeof(buf), "null");
    else snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_active_sessions_resolve_max_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
