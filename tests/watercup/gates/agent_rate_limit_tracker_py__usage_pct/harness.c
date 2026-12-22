/* gate: rate_limit_tracker (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include "watercup.h"
#include "slermes_json.h"

extern double rt_usage_pct_json(const json_t *bucket);
static void run_one(const char *arg) {
    WCUP_BEGIN("rt_usage_pct_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double r = rt_usage_pct_json(fx ? json_obj_get(fx, "bucket") : NULL);
    char buf[64]; if (isinf(r)) snprintf(buf, sizeof(buf), "inf"); else { for (int prec = 15; prec <= 17; prec++) { snprintf(buf, sizeof(buf), "%.*g", prec, r); if (strtod(buf, NULL) == r) break; } if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')) strncat(buf, ".0", sizeof(buf) - strlen(buf) - 1); } WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("rt_usage_pct_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
