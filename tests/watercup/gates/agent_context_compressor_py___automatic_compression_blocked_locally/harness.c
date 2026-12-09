/* gate: agent_context_compressor_py___automatic_compression_blocked_locally
 * Wired harness (was a traced copy calling the tab-packed
 * ctxc_u_* fragment). Calls the faithful flow port with a
 * NULL io seam (logger/durable seams inert; quiet_mode set).
 * Fixture offsets are seconds-from-now (monotonic for
 * cooldowns, wall for the recovery deadline). Renders
 * "<blocked>|<deadlinecat>|<ineffective_count>" with
 * deadlinecat in {0, armed, past} read back from state. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "hermes_json.h"

extern int cc_flow_automatic_compression_blocked_locally(void *io, json_t *state,
                                                        double now, double wall,
                                                        int ignore_cooldown);

static double mono_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static double fx_num(const json_t *fx, const char *key, int *present) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    *present = (v && v->type == JSON_NUMBER);
    return *present ? json_number_value(v) : 0.0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_automatic_compression_blocked_locally");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    double wall = (double)time(NULL);
    json_t *state = json_object();
    int pres = 0;
    double v = fx_num(fx, "cooldown_in", &pres);
    json_set(state, "_summary_failure_cooldown_until", json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "structural_in", &pres);
    json_set(state, "_structural_no_op_backoff_until", json_number(pres ? now + v : 0.0));
    v = fx_num(fx, "ineffective", &pres);
    json_set(state, "_ineffective_compression_count", json_number(v));
    v = fx_num(fx, "deadline_in", &pres);
    json_set(state, "_anti_thrash_recovery_deadline", json_number(pres ? wall + v : 0.0));
    json_set(state, "quiet_mode", json_bool(true));
    const json_t *ic = fx ? json_obj_get(fx, "ignore_cooldown") : NULL;
    int ignore = (ic && ic->type == JSON_BOOL && ic->bool_val) ? 1 : 0;
    int blocked = cc_flow_automatic_compression_blocked_locally(NULL, state, now, wall, ignore);
    const json_t *dlv = json_obj_get(state, "_anti_thrash_recovery_deadline");
    double dl = (dlv && dlv->type == JSON_NUMBER) ? json_number_value(dlv) : 0.0;
    const char *cat = "past";
    if (dl == 0.0) cat = "0";
    else if (dl > wall) cat = "armed";
    long cnt = 0;
    const json_t *cv = json_obj_get(state, "_ineffective_compression_count");
    if (cv && cv->type == JSON_NUMBER) cnt = (long)json_number_value(cv);
    char pack[128];
    snprintf(pack, sizeof(pack), "%s|%s|%ld", blocked ? "true" : "false", cat, cnt);
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_automatic_compression_blocked_locally");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_flow_automatic_compression_blocked_locally <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
