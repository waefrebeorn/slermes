/* gate: port__agent_context_compressor_py__get_active_compression_failure_cooldown
 * Wired harness. Calls cc_flow_get_active_compression_failure_cooldown
 * with scripted store seam. Renders result (until|remaining rounded
 * %.0f, error) or "null", plus local-cooldown-still-set flag. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"

typedef struct {
    json_t *(*call)(void *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} io_shim_t;

extern json_t *cc_flow_get_active_compression_failure_cooldown(void *io,
                                                              json_t *state,
                                                              double now_mono,
                                                              double now_wall,
                                                              int refresh);

extern double cc_state_num(const json_t *state, const char *key, double def);

static json_t *g_store_state;
static int g_raise;

static json_t *store_call(void *io_, const char *name, json_t *args) {
    (void)io_;
    (void)args;
    if (strcmp(name, "get_compression_failure_cooldown") != 0)
        return json_null();
    if (g_raise) {
        json_t *r = json_object();
        json_set(r, "__raise__", json_bool(true));
        return r;
    }
    return g_store_state ? json_copy(g_store_state) : json_null();
}

static double mono_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static double fx_num(const json_t *fx, const char *key, int *present) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    *present = (v && v->type == JSON_NUMBER);
    return *present ? v->num_val : 0.0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_get_active_compression_failure_cooldown");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    double wall = (double)time(NULL);
    json_t *state = json_object();
    int pres = 0;
    double v = fx_num(fx, "local_in", &pres);
    json_set(state, "_summary_failure_cooldown_until",
             json_number(pres ? now + v : 0.0));
    const json_t *ev = fx ? json_obj_get(fx, "error") : NULL;
    json_set(state, "_last_summary_error",
             (ev && ev->type == JSON_STRING) ? json_copy(ev) : json_null());
    const json_t *pf = fx ? json_obj_get(fx, "persist_failed") : NULL;
    json_set(state, "_cooldown_persist_failed",
             json_bool(pf && pf->type == JSON_BOOL && pf->bool_val));
    const json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
    json_set(state, "_session_id",
             json_string((sv && sv->type == JSON_STRING) ? sv->str_val : ""));
    g_store_state = fx ? json_obj_get(fx, "store") : NULL;
    const json_t *rv = fx ? json_obj_get(fx, "raise") : NULL;
    g_raise = (rv && rv->type == JSON_BOOL && rv->bool_val) ? 1 : 0;
    const json_t *rf = fx ? json_obj_get(fx, "refresh") : NULL;
    int refresh = (rf && rf->type == JSON_BOOL && rf->bool_val) ? 1 : 0;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = store_call;
    io.state = state;
    json_t *r = cc_flow_get_active_compression_failure_cooldown(
        (void *)&io, state, now, wall, refresh);
    char pack[512];
    if (r && r->type == JSON_OBJECT) {
        const json_t *rv2 = json_obj_get(r, "remaining_seconds");
        const json_t *ev2 = json_obj_get(r, "error");
        /* cooldown_until is WALL-CLOCK dependent (Python computes time.time()+remaining as a float, the C side
         * uses the harness's whole-second wall), so under the old (uv - wall) rendering the store path was off
         * by 1 (fractional vs integer wall). The comparable fields are remaining_seconds, error and the state
         * flag. */
        snprintf(pack, sizeof(pack), "%.0f|%s|%s",
                 (rv2 && rv2->type == JSON_NUMBER) ? rv2->num_val : 0.0,
                 (ev2 && ev2->type == JSON_STRING) ? ev2->str_val : "null",
                 cc_state_num(state, "_summary_failure_cooldown_until", 0.0) > now
                     ? "set" : "clear");
    } else {
        snprintf(pack, sizeof(pack), "null|%s",
                 cc_state_num(state, "_summary_failure_cooldown_until", 0.0) > now
                     ? "set" : "clear");
    }
    WCUP_VALSTR(pack);
    if (r) json_free(r);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_get_active_compression_failure_cooldown");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
