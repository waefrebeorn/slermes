/* t_port_credential_pool_model_cooldowns.c -- harness for the
 * first-429 rotation decision of agent/credential_pool_model_cooldowns.py.
 *
 * One JSON object per input line in: {"func","in"} -> {"func","out",...echo}.
 *   in.error_context  dict-or-null  (subscription_window / reason / message / reset_at)
 *   in.now            float         the scripted time.time() seam
 *   in.model          str-or-null   the requested model
 *   in.failed         dict-or-null  the credential that 429'd (id / runtime_api_key)
 *   in.io.pool.entries array        the scripted pool.entries() seam result
 * out = {"ret": bool, "pool_entries_calls": N} -- the second member is the
 * short-circuit: first_429_rotates must not consult pool.entries() unless the
 * allowance is unspent AND the reset outlasts a live wait.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_credential_pool_model_cooldowns.h"

static int g_entries_calls;

/* pool.entries() seam: the fixture array is borrowed, the callee owns a copy. */
static json_t *entries_seam(void *self) {
    json_t *entries = (json_t *)self;
    g_entries_calls++;
    return entries ? json_copy(entries) : json_array();
}

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[1 << 17];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *args, *out, *ec, *model, *failed, *io;
        const char *func;
        cpmc_pool_t pool;
        int ret = 0;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        /* The fixture nests the call's arguments under "in" (the standard repo
         * shape: {"func","in"} -> {"func","in","out"}). */
        args = json_obj_get(in, "in");
        ec = json_obj_get(args, "error_context");
        model = json_obj_get(args, "model");
        failed = json_obj_get(args, "failed");
        io = json_obj_get(args, "io");
        pool.entries = entries_seam;
        pool.self = json_obj_get(io, "pool.entries");
        g_entries_calls = 0;

        if (!strcmp(func, "account_window_spent")) {
            ret = cpmc_account_window_spent(ec) ? 1 : 0;
        } else if (!strcmp(func, "usage_allowance_spent")) {
            ret = cpmc_usage_allowance_spent(ec) ? 1 : 0;
        } else if (!strcmp(func, "_reset_outlasts_live_wait")) {
            ret = cpmc_reset_outlasts_live_wait(ec, json_get_num(args, "now", 0.0)) ? 1 : 0;
        } else if (!strcmp(func, "_idle_sibling")) {
            ret = cpmc_idle_sibling(&pool, failed, model, json_get_num(args, "now", 0.0)) ? 1 : 0;
        } else if (!strcmp(func, "first_429_rotates")) {
            ret = cpmc_first_429_rotates(ec, &pool, failed, model, json_get_num(args, "now", 0.0)) ? 1 : 0;
        }

        out = json_object();
        json_set(out, "ret", json_bool(ret != 0));
        json_set(out, "pool_entries_calls", json_number((double)g_entries_calls));
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        {
            size_t i;
            for (i = 0; i < json_object_size(in); i++) {
                const char *k = json_object_get_key_at(in, i);
                if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
                fputs(",", stdout);
                emit_key(k, json_copy(json_object_get_at(in, i)));
            }
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
