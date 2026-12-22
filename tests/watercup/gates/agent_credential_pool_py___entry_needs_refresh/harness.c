/* gate: agent_credential_pool_py___entry_needs_refresh (wired)
 * cp_flow_io_t layout mirrors src/agent/port_credential_pool_flow.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

typedef struct cp_flow_io_t {
    json_t *(*call)(struct cp_flow_io_t *io, const char *name, json_t *args);
    json_t *trace;
    json_t *state;
    void *ctx;
} cp_flow_io_t;

extern bool cp_entry_needs_refresh(cp_flow_io_t *io, const json_t *entry);

static json_t *scripted_call(cp_flow_io_t *io, const char *name, json_t *args) {
    (void)args;
    const json_t *fx = (const json_t *)io->ctx;
    const json_t *ex = fx ? json_obj_get(fx, "expiring") : NULL;
    bool expiring = ex && ex->type == JSON_BOOL && ex->bool_val;
    if (strcmp(name, "plugin_refresh_hook") == 0) {
        const json_t *hk = fx ? json_obj_get(fx, "hook") : NULL;
        if (hk && hk->type == JSON_BOOL && hk->bool_val)
            return json_string("hook");
        return json_null();
    }
    if (strcmp(name, "plugin_row_is_expiring") == 0 ||
        strcmp(name, "_codex_access_token_is_expiring") == 0 ||
        strcmp(name, "_xai_access_token_is_expiring") == 0)
        return json_bool(expiring);
    if (strcmp(name, "_xai_proactive_refresh_skew_seconds") == 0)
        return json_number(300);
    return json_null();
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cp_entry_needs_refresh");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_object();
    json_set(state, "provider", json_copy(json_obj_get(fx, "provider")));
    cp_flow_io_t io = {scripted_call, NULL, state, fx};
    const json_t *entry = json_obj_get(fx, "entry");
    bool r = cp_entry_needs_refresh(&io, entry);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cp_entry_needs_refresh");
    json_free(state);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
