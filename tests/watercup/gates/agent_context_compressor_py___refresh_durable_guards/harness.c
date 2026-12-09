/* gate: agent_context_compressor_py___refresh_durable_guards (wired)
 * Calls cc_flow_refresh_durable_guards. Seams: cooldown refresh
 * delegates to the real cc_flow_get_active port (store seam
 * scripted); ineffective-load sets count from fixture. Raise
 * flags model Python exception swallowing. Renders
 * cooldown_set|error|ineffective. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "hermes_json.h"

typedef struct {
    json_t *(*call)(void *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} io_shim_t;

extern void cc_flow_refresh_durable_guards(void *io, json_t *state,
                                           double now_mono, double now_wall);
extern json_t *cc_flow_get_active_compression_failure_cooldown(void *io,
                                                              json_t *state,
                                                              double now_mono,
                                                              double now_wall,
                                                              int refresh);
extern void cc_state_set_num(json_t *state, const char *key, double val);

static double g_now;
static double g_wall;
static json_t *g_store_state;
static int g_raise_cooldown;
static int g_raise_load;
static double g_load_count;

static json_t *refresh_call(void *io_, const char *name, json_t *args) {
    io_shim_t *io = (io_shim_t *)io_;
    if (strcmp(name, "get_active_compression_failure_cooldown") == 0) {
        if (g_raise_cooldown) {
            json_t *r = json_object();
            json_set(r, "__raise__", json_bool(true));
            return r;
        }
        return cc_flow_get_active_compression_failure_cooldown(
            io_, io->state, g_now, g_wall, 1);
    }
    if (strcmp(name, "get_compression_failure_cooldown") == 0) {
        return g_store_state ? json_copy(g_store_state) : json_null();
    }
    if (strcmp(name, "_load_ineffective_compression_count") == 0) {
        if (g_raise_load) {
            json_t *r = json_object();
            json_set(r, "__raise__", json_bool(true));
            return r;
        }
        cc_state_set_num(io->state, "_ineffective_compression_count", g_load_count);
        return json_null();
    }
    (void)args;
    return json_null();
}

static double mono_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_refresh_durable_guards");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    double now = mono_now();
    g_now = now;
    g_wall = (double)time(NULL);
    json_t *state = json_object();
    const json_t *lv = fx ? json_obj_get(fx, "local_in") : NULL;
    double local_in = (lv && lv->type == JSON_NUMBER) ? lv->num_val : 0.0;
    json_set(state, "_summary_failure_cooldown_until",
             json_number(lv ? now + local_in : 0.0));
    const json_t *ev = fx ? json_obj_get(fx, "error") : NULL;
    json_set(state, "_last_summary_error",
             (ev && ev->type == JSON_STRING) ? json_copy(ev) : json_null());
    json_set(state, "_cooldown_persist_failed", json_bool(false));
    json_set(state, "_session_id", json_string("s1"));
    const json_t *iv = fx ? json_obj_get(fx, "ineffective") : NULL;
    json_set(state, "_ineffective_compression_count",
             json_number((iv && iv->type == JSON_NUMBER) ? iv->num_val : 0.0));
    g_store_state = fx ? json_obj_get(fx, "store") : NULL;
    const json_t *rc = fx ? json_obj_get(fx, "raise_cooldown") : NULL;
    g_raise_cooldown = (rc && rc->type == JSON_BOOL && rc->bool_val) ? 1 : 0;
    const json_t *rl = fx ? json_obj_get(fx, "raise_load") : NULL;
    g_raise_load = (rl && rl->type == JSON_BOOL && rl->bool_val) ? 1 : 0;
    const json_t *lc = fx ? json_obj_get(fx, "load_count") : NULL;
    g_load_count = (lc && lc->type == JSON_NUMBER) ? lc->num_val : 0.0;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = refresh_call;
    io.state = state;
    cc_flow_refresh_durable_guards((void *)&io, state, now, g_wall);
    const json_t *cu = json_obj_get(state, "_summary_failure_cooldown_until");
    const json_t *le = json_obj_get(state, "_last_summary_error");
    const json_t *ic = json_obj_get(state, "_ineffective_compression_count");
    char pack[512];
    snprintf(pack, sizeof(pack), "%s|%s|%ld",
             (cu && cu->type == JSON_NUMBER && cu->num_val > now) ? "set" : "clear",
             (le && le->type == JSON_STRING) ? le->str_val : "null",
             (ic && ic->type == JSON_NUMBER) ? (long)ic->num_val : -1);
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_refresh_durable_guards");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
