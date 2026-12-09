/* gate: session reset/record/clear family (FN baked per gate). */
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

#ifndef GATE_FN
#define GATE_FN cc_flow_on_session_end
#endif
#ifndef GATE_LABEL
#define GATE_LABEL "cc_flow_on_session_end"
#endif
#ifndef GATE_KIND
#define GATE_KIND 0
#endif

extern void cc_flow_on_session_end(void *io, json_t *state,
                                   const char *session_id, const json_t *messages);
extern void cc_flow_record_completed_compaction(void *io, json_t *state,
                                                int used_fallback, int feasibility_skip);
extern int cc_flow_clear_compression_failure_cooldown(void *io, json_t *state);
extern void cc_state_set_null(json_t *state, const char *key);
extern double cc_state_num(const json_t *state, const char *key, double def);
extern int cc_state_truthy(const json_t *v);

static int g_cancelled;
static int g_writes;
static char g_write_log[256];

static json_t *sess_call(void *io_, const char *name, json_t *args) {
    io_shim_t *io = (io_shim_t *)io_;
    if (strcmp(name, "_prepared_discard") == 0) {
        cc_state_set_null(io->state, "prepared_compaction");
        strncat(g_write_log, "_prepared_discard;", sizeof(g_write_log) - strlen(g_write_log) - 1);
        return json_null();
    }
    if (strcmp(name, "_compression_cancelled") == 0) {
        return json_bool(g_cancelled ? true : false);
    }
    if (strncmp(name, "set_", 4) == 0 || strncmp(name, "clear_", 6) == 0) {
        g_writes++;
        const json_t *v = args ? json_obj_get(args, "value") : NULL;
        char vb[64];
        if (v && v->type == JSON_NUMBER) snprintf(vb, sizeof(vb), "%ld", (long)v->num_val);
        else snprintf(vb, sizeof(vb), "-");
        strncat(g_write_log, name, sizeof(g_write_log) - strlen(g_write_log) - 1);
        strncat(g_write_log, "=", sizeof(g_write_log) - strlen(g_write_log) - 1);
        strncat(g_write_log, vb, sizeof(g_write_log) - strlen(g_write_log) - 1);
        strncat(g_write_log, ";", sizeof(g_write_log) - strlen(g_write_log) - 1);
        return json_null();
    }
    (void)args;
    return json_null();
}

static void run_one(const char *arg) {
    WCUP_BEGIN(GATE_LABEL);
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
    const char *sid = (sv && sv->type == JSON_STRING) ? sv->str_val : "";
    json_set(state, "_session_id", json_string(sid));
    json_set(state, "_ineffective_compression_count", json_number(5.0));
    json_set(state, "_consecutive_timeout_failures", json_number(2.0));
    json_set(state, "_summary_failure_cooldown_until", json_number(12345.0));
    json_set(state, "_fallback_compression_streak", json_number(3.0));
    json_set(state, "_last_compression_savings_pct", json_number(42.0));
    json_set(state, "_previous_summary", json_string("old"));
    json_set(state, "_structural_no_op_backoff_until", json_number(999.0));
    json_set(state, "_verify_compaction_cleared_threshold", json_bool(false));
    json_set(state, "_consecutive_overload_aborts", json_number(4.0));
    json_set(state, "_last_summary_error", json_string("boom"));
    const json_t *pv = fx ? json_obj_get(fx, "prepared") : NULL;
    if (pv && pv->type == JSON_BOOL && pv->bool_val)
        json_set(state, "prepared_compaction", json_object());
    else
        json_set(state, "prepared_compaction", json_null());
    const json_t *cv = fx ? json_obj_get(fx, "cancelled") : NULL;
    g_cancelled = (cv && cv->type == JSON_BOOL && cv->bool_val) ? 1 : 0;
    g_writes = 0;
    g_write_log[0] = '\0';
    /* seed streak from fixture when given */
    const json_t *stv = fx ? json_obj_get(fx, "streak") : NULL;
    if (stv && stv->type == JSON_NUMBER)
        json_set(state, "_fallback_compression_streak", json_number(stv->num_val));
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = sess_call;
    io.state = state;
    char pack[1024];
#if GATE_KIND == 0
    cc_flow_on_session_end((void *)&io, state, sid, NULL);
    const json_t *prep = json_obj_get(state, "prepared_compaction");
    const json_t *prev = json_obj_get(state, "_previous_summary");
    snprintf(pack, sizeof(pack), "%ld|%ld|%.0f|%ld|%.0f|%s|%s|%s",
             (long)cc_state_num(state, "_ineffective_compression_count", -1),
             (long)cc_state_num(state, "_consecutive_timeout_failures", -1),
             cc_state_num(state, "_summary_failure_cooldown_until", -1),
             (long)cc_state_num(state, "_fallback_compression_streak", -1),
             cc_state_num(state, "_last_compression_savings_pct", -1),
             (prep && prep->type != JSON_NULL) ? "present" : "absent",
             (prev && prev->type == JSON_NULL) ? "null" : "set",
             strstr(g_write_log, "_prepared_discard") ? "discarded" : "kept");
#elif GATE_KIND == 1
    const json_t *uf = fx ? json_obj_get(fx, "used_fallback") : NULL;
    const json_t *fs = fx ? json_obj_get(fx, "feasibility_skip") : NULL;
    cc_flow_record_completed_compaction(
        (void *)&io, state,
        (uf && uf->type == JSON_BOOL && uf->bool_val) ? 1 : 0,
        (fs && fs->type == JSON_BOOL && fs->bool_val) ? 1 : 0);
    const json_t *vf = json_obj_get(state, "_verify_compaction_cleared_threshold");
    snprintf(pack, sizeof(pack), "%ld|%.0f|%s|%ld|%d|%s",
             (long)cc_state_num(state, "_fallback_compression_streak", -1),
             cc_state_num(state, "_structural_no_op_backoff_until", -1),
             (vf && vf->type == JSON_BOOL && vf->bool_val) ? "true" : "false",
             (long)cc_state_num(state, "_consecutive_overload_aborts", -1),
             g_writes, g_write_log);
#else
    int ok = cc_flow_clear_compression_failure_cooldown((void *)&io, state);
    const json_t *le = json_obj_get(state, "_last_summary_error");
    snprintf(pack, sizeof(pack), "%s|%.0f|%s|%d|%s",
             ok ? "true" : "false",
             cc_state_num(state, "_summary_failure_cooldown_until", -1),
             (le && le->type == JSON_STRING) ? le->str_val : "null",
             g_writes, g_write_log);
#endif
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END(GATE_LABEL);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
