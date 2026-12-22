/* gate: agent_interrupt_compat_py___accepts_keyword (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool ic_accepts_keyword_params(const json_t *params, const char *name);

static void run_one(const char *arg) {
    WCUP_BEGIN("ic_accepts_keyword_params");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *params = fx ? json_obj_get(fx, "params") : NULL;
    const json_t *nv = fx ? json_obj_get(fx, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
    bool r = ic_accepts_keyword_params(params, name);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ic_accepts_keyword_params");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
