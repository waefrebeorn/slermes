/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *crt_format_toml_value_json(const json_t *v);
static void run_one(const char *arg) {
    WCUP_BEGIN("crt_format_toml_value_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *v = fx ? json_obj_get(fx, "v") : NULL;
    char *r = crt_format_toml_value_json(v);
    WCUP_VALSTR(r ? r : "exc:ValueError");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("crt_format_toml_value_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
