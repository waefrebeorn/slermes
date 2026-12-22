/* gate: port__agent_context_compressor_py__bind_session_state (wired)
 * Calls cc_flow_bind_session_state with scripted io seams
 * (loads inert; discard clears prepared_compaction in state).
 * Renders sid|db|persistence|prepared|ineffective|timeouts */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

typedef struct {
    json_t *(*call)(void *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} io_shim_t;

extern void cc_flow_bind_session_state(void *io, json_t *state,
                                       const json_t *session_db,
                                       const char *session_id,
                                       const json_t *persistence);
extern void cc_state_set_null(json_t *state, const char *key);

static json_t *bind_call(void *io_, const char *name, json_t *args) {
    io_shim_t *io = (io_shim_t *)io_;
    (void)args;
    if (strcmp(name, "_prepared_discard") == 0)
        cc_state_set_null(io->state, "prepared_compaction");
    return json_null();
}

static const char *fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_flow_bind_session_state");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    const char *cur_db = fx_str(fx, "cur_db");
    json_set(state, "_session_db", json_string(cur_db ? cur_db : ""));
    const char *cur_p = fx_str(fx, "cur_persistence");
    json_set(state, "_persistence", json_string(cur_p ? cur_p : ""));
    json_set(state, "_session_id", json_string(fx_str(fx, "cur_sid") ? fx_str(fx, "cur_sid") : ""));
    if (fx && json_obj_get(fx, "prepared") &&
        json_obj_get(fx, "prepared")->type == JSON_BOOL &&
        json_obj_get(fx, "prepared")->bool_val)
        json_set(state, "prepared_compaction", json_object());
    else
        json_set(state, "prepared_compaction", json_null());
    json_set(state, "_ineffective_compression_count", json_number(7.0));
    json_set(state, "_consecutive_timeout_failures", json_number(3.0));
    const json_t *dbv = fx ? json_obj_get(fx, "db") : NULL;
    /* same_store fixture: pass the very node stored in state (Python `is`) */
    const json_t *same_store_v = fx ? json_obj_get(fx, "same_store") : NULL;
    if (same_store_v && same_store_v->type == JSON_BOOL && same_store_v->bool_val)
        dbv = json_obj_get(state, "_session_db");
    const json_t *pv = fx ? json_obj_get(fx, "persistence") : NULL;
    io_shim_t io;
    memset(&io, 0, sizeof(io));
    io.call = bind_call;
    io.state = state;
    cc_flow_bind_session_state((void *)&io, state,
                               (dbv && dbv->type == JSON_STRING) ? dbv : NULL,
                               fx_str(fx, "session_id"),
                               (pv && pv->type == JSON_STRING) ? pv : NULL);
    const json_t *sidv = json_obj_get(state, "_session_id");
    const json_t *db_o = json_obj_get(state, "_session_db");
    const json_t *pe_o = json_obj_get(state, "_persistence");
    const json_t *prep = json_obj_get(state, "prepared_compaction");
    const json_t *ineff = json_obj_get(state, "_ineffective_compression_count");
    const json_t *tof = json_obj_get(state, "_consecutive_timeout_failures");
    char pack[512];
    snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%ld|%ld",
             (sidv && sidv->type == JSON_STRING) ? sidv->str_val : "",
             (db_o && db_o->type == JSON_STRING) ? db_o->str_val : "null",
             (pe_o && pe_o->type == JSON_STRING) ? pe_o->str_val : "null",
             (prep && prep->type != JSON_NULL) ? "present" : "absent",
             (ineff && ineff->type == JSON_NUMBER) ? (long)ineff->num_val : -1,
             (tof && tof->type == JSON_NUMBER) ? (long)tof->num_val : -1);
    WCUP_VALSTR(pack);
    json_free(state);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_flow_bind_session_state");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
