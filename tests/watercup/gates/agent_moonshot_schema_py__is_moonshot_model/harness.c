/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include <windows.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool is_moonshot_model(const char *model);
static void run_one(const char *arg) {
    WCUP_BEGIN("is_moonshot_model");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *mv = fx ? json_obj_get(fx, "model") : NULL;
    const char *model = (mv && mv->type == JSON_STRING) ? mv->str_val : NULL;
    bool r = is_moonshot_model(model);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("is_moonshot_model");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
