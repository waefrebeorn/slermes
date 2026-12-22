/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern int config_is_ssh_remote_tilde_cwd(const char *backend, const char *cwd);
static void run_one(const char *arg) {
    WCUP_BEGIN("config_is_ssh_remote_tilde_cwd");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *bv = fx ? json_obj_get(fx, "backend") : NULL;
    const json_t *cv = fx ? json_obj_get(fx, "cwd") : NULL;
    const char *backend = (bv && bv->type == JSON_STRING) ? bv->str_val : NULL;
    const char *cwd = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
    int r = config_is_ssh_remote_tilde_cwd(backend, cwd);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("config_is_ssh_remote_tilde_cwd");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
