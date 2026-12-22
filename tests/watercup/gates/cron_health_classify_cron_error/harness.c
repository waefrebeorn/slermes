/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern const char *classify_cron_error(const char *raw);
static void run_one(const char *arg) {
    WCUP_BEGIN("classify_cron_error");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *rv = fx ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING) ? rv->str_val : NULL;
    const char *r = classify_cron_error(raw);
    WCUP_VALSTR(r ? r : "unknown");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("classify_cron_error");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
