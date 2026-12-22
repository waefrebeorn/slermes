/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *cli_gateway_platforms_signal_rate_limit__format_wait(int seconds, char *buf, size_t bufsz);
static void run_one(const char *arg) {
    WCUP_BEGIN("cli_gateway_platforms_signal_rate_limit__format_wait");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *svv = fx ? json_obj_get(fx, "seconds") : NULL;
    int secs = (svv && svv->type == JSON_NUMBER) ? (int)svv->num_val : 0;
    char buf[128];
    char *r = cli_gateway_platforms_signal_rate_limit__format_wait(secs, buf, sizeof(buf));
    WCUP_VALSTR(r ? r : "");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cli_gateway_platforms_signal_rate_limit__format_wait");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
