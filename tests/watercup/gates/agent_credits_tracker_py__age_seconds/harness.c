/* gate: agent_credits_tracker_py__age_seconds (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "watercup.h"
#include "slermes_json.h"

extern double credits_age_seconds(double captured_at, double now);

static void run_one(const char *arg) {
    WCUP_BEGIN("credits_age_seconds");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double captured = 0.0, now = 0.0;
    const json_t *cv = fx ? json_obj_get(fx, "captured_at") : NULL;
    if (cv && cv->type == JSON_NUMBER) captured = cv->num_val;
    const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    if (nv && nv->type == JSON_NUMBER) now = nv->num_val;
    double r = credits_age_seconds(captured, now);
    char buf[64];
    if (isinf(r)) snprintf(buf, sizeof(buf), "inf");
    else {
        snprintf(buf, sizeof(buf), "%.15g", r);
        if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E'))
            strncat(buf, ".0", sizeof(buf) - strlen(buf) - 1);
    }
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("credits_age_seconds");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
