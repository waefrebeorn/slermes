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


extern bool ssb_is_valid_env_name(const char *name);
static void run_one(const char *arg) {
    WCUP_BEGIN("ssb_is_valid_env_name");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *nv = fx ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
    bool r = ssb_is_valid_env_name(name);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ssb_is_valid_env_name");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
