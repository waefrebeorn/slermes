/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern int cc_is_compaction_progress_status(const char *text, int marked);
static void run_one(const char *arg) {
    WCUP_BEGIN("cc_is_compaction_progress_status");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
    const json_t *mv = fx ? json_obj_get(fx, "marked") : NULL;
    int marked = (mv && mv->type == JSON_BOOL && mv->bool_val) ? 1 : 0;
    int r = cc_is_compaction_progress_status(text, marked);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_is_compaction_progress_status");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
