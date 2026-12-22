/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool pet_is_generated_value(const char *created_by);
static void run_one(const char *arg) {
    WCUP_BEGIN("pet_is_generated_value");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *cv = fx ? json_obj_get(fx, "created_by") : NULL;
    const char *cb = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
    bool r = pet_is_generated_value(cb);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("pet_is_generated_value");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
