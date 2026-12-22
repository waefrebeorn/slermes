/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern long mm_get_next_probe_tier(long current_length);
static void run_one(const char *arg) {
    WCUP_BEGIN("mm_get_next_probe_tier");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *cv = fx ? json_obj_get(fx, "current_length") : NULL;
    long cur = (cv && cv->type == JSON_NUMBER) ? (long)cv->num_val : 0;
    long r = mm_get_next_probe_tier(cur);
    char buf[64];
    if (r < 0) snprintf(buf, sizeof(buf), "null");
    else snprintf(buf, sizeof(buf), "%ld", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("mm_get_next_probe_tier");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
