/* gate: agent_context_compressor_py___record_ineffective_compression_verdict (wired) */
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

extern void cc_flow_record_ineffective_compression_verdict(void *io, json_t *state, long count);

static int g_writes;
static long g_last_write;

static json_t *rec_call(void *io_, const char *name, json_t *args) {
    (void)io_;
    (void)name;
    if (strncmp(name, "set_", 4) == 0) {
        g_writes++;
        json_t *v = args ? json_obj_get(args, "value") : NULL;
        g_last_write = (v && v->type == JSON_NUMBER) ? (long)v->num_val : -999;
    }
    return json_null();
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_record_ineffective_compression_verdict");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
    json_set(state, "_session_id", json_string((sv && sv->type == JSON_STRING) ? sv->str_val : ""));
    const json_t *iv = fx ? json_obj_get(fx, "current") : NULL;
    json_set(state, "_ineffective_compression_count",
             json_number((iv && iv->type == JSON_NUMBER) ? iv->num_val : 0.0));
    const json_t *cv = fx ? json_obj_get(fx, "count") : NULL;
    long count = (cv && cv->type == JSON_NUMBER) ? (long)cv->num_val : 0;
    g_writes = 0;
    g_last_write = -999;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = rec_call;
    io.state = state;
    cc_flow_record_ineffective_compression_verdict((void *)&io, state, count);
    const json_t *now_v = json_obj_get(state, "_ineffective_compression_count");
    char pack[128];
    snprintf(pack, sizeof(pack), "%ld|%d|%ld",
             (now_v && now_v->type == JSON_NUMBER) ? (long)now_v->num_val : -1,
             g_writes, g_last_write);
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_record_ineffective_compression_verdict");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
