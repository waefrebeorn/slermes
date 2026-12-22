/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


static char *err_arg(const json_t *fx) {
    const json_t *ev = fx ? json_obj_get(fx, "err") : NULL;
    if (!ev) return strdup("");
    if (ev->type == JSON_STRING) return strdup(ev->str_val ? ev->str_val : "");
    return json_dumps_default((json_t *)ev);
}

extern int cli_gateway_platforms_signal_rate_limit__is_signal_rate_limit_error(const char *err);
static void run_one(const char *arg) {
    WCUP_BEGIN("cli_gateway_platforms_signal_rate_limit__is_signal_rate_limit_error");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *ea = err_arg(fx);
    int r = cli_gateway_platforms_signal_rate_limit__is_signal_rate_limit_error(ea);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cli_gateway_platforms_signal_rate_limit__is_signal_rate_limit_error");
    free(ea);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
