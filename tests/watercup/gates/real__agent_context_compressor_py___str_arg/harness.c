/* gate: real__agent_context_compressor_py___str_arg (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *cc_str_arg(const json_t *args, const char *key, const char *def);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_str_arg");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *args = fx ? json_obj_get(fx, "args") : NULL;
    const json_t *kv = fx ? json_obj_get(fx, "key") : NULL;
    const char *key = (kv && kv->type == JSON_STRING) ? kv->str_val : "";
    const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
    const char *def = (dv && dv->type == JSON_STRING) ? dv->str_val : "";
    char *r = cc_str_arg(args, key, def);
    WCUP_VALSTR(r ? r : "");
    free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_str_arg");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
