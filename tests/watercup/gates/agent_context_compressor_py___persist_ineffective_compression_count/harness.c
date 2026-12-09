/* gate: durable counter family (FN baked per gate via header copy).
 * Seam: getters return scripted stored value / raise marker;
 * setters record writes. Render per-gate FN_RESULT macro path. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "hermes_json.h"

typedef struct {
    json_t *(*call)(void *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} io_shim_t;

#ifndef DUR_FN
#define DUR_FN cc_flow_persist_ineffective_compression_count
#endif
#ifndef DUR_LABEL
#define DUR_LABEL "cc_flow_persist_ineffective_compression_count"
#endif
#ifndef DUR_KIND
#define DUR_KIND 1
#endif

extern int DUR_FN(void *io, json_t *state);

static json_t *g_stored;
static int g_has_stored;
static int g_raise;
static int g_writes;
static long g_last_write;

static json_t *durable_call(void *io_, const char *name, json_t *args) {
    (void)io_;
    if (strncmp(name, "get_", 4) == 0) {
        if (g_raise) {
            json_t *r = json_object();
            json_set(r, "__raise__", json_bool(true));
            return r;
        }
        return g_has_stored ? json_copy(g_stored) : json_null();
    }
    if (strncmp(name, "set_", 4) == 0) {
        if (g_raise) {
            json_t *r = json_object();
            json_set(r, "__raise__", json_bool(true));
            return r;
        }
        g_writes++;
        json_t *v = args ? json_obj_get(args, "value") : NULL;
        g_last_write = (v && v->type == JSON_NUMBER) ? (long)v->num_val : -999;
        return json_null();
    }
    (void)args;
    return json_null();
}

static void run_one(const char *arg) {
    WCUP_BEGIN(DUR_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
    json_set(state, "_session_id",
             json_string((sv && sv->type == JSON_STRING) ? sv->str_val : ""));
    const json_t *iv = fx ? json_obj_get(fx, "initial") : NULL;
    json_set(state, "_ineffective_compression_count",
             json_number((iv && iv->type == JSON_NUMBER) ? iv->num_val : 0.0));
    json_set(state, "_fallback_compression_streak",
             json_number((iv && iv->type == JSON_NUMBER) ? iv->num_val : 0.0));
    g_stored = fx ? json_obj_get(fx, "stored") : NULL;
    g_has_stored = g_stored != NULL;
    const json_t *rv = fx ? json_obj_get(fx, "raise") : NULL;
    g_raise = (rv && rv->type == JSON_BOOL && rv->bool_val) ? 1 : 0;
    g_writes = 0;
    g_last_write = -999;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = durable_call;
    io.state = state;
#if DUR_KIND == 1
    int ok = DUR_FN((void *)&io, state);
    char pack[256];
    snprintf(pack, sizeof(pack), "%s|%d|%ld", ok ? "true" : "false", g_writes, g_last_write);
    WCUP_VALSTR(pack);
#else
    DUR_FN((void *)&io, state);
    const json_t *cv = json_obj_get(state, "_ineffective_compression_count");
    const json_t *sv2 = json_obj_get(state, "_fallback_compression_streak");
    char pack[256];
    /* render both counters so load gates for either attr discriminate */
    snprintf(pack, sizeof(pack), "%ld|%ld",
             (cv && cv->type == JSON_NUMBER) ? (long)cv->num_val : -1,
             (sv2 && sv2->type == JSON_NUMBER) ? (long)sv2->num_val : -1);
    WCUP_VALSTR(pack);
#endif
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(DUR_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
