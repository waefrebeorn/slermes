/* gate: agent_context_compressor_py___ground_historical_task_snapshot (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_ground_historical_task_snapshot(const char *summary,
                                                const json_t *messages);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_ground_historical_task_snapshot");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *sv = fx ? json_obj_get(fx, "summary") : NULL;
    const char *text = (sv && sv->type == JSON_STRING) ? sv->str_val : "";
    const json_t *msgs = fx ? json_obj_get(fx, "messages") : NULL;
    char *r = cc_ground_historical_task_snapshot(text, msgs);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_ground_historical_task_snapshot");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
