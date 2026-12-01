/* t_port_scheduler_delivery_unloaded.c — harness for scheduler_delivery_unloaded.
 * Reads {"func","in"} JSONL on stdin; emits {"func","in","out"} JSONL.
 * NAME-ONLY seam trace; scripted I/O in in.io (name -> result | [results]).
 * Result shape: {"ret":v, "raise":{"type","message",...}, "state":{...}}.
 */
#include "hermes_json.h"
#include "cron/scheduler_delivery_unloaded.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { json_t *io; json_t *cursors; } sc_t;

static json_t *script_next(sc_t *sc, const char *name) {
    if (!sc || !sc->io) return NULL;
    json_t *entry = json_obj_get(sc->io, name);
    if (!entry) return NULL;
    if (entry->type == JSON_ARRAY) {
        double cur = json_get_num(sc->cursors, name, 0);
        size_t idx = (size_t)cur;
        if (idx >= json_len(entry)) return NULL;
        json_set(sc->cursors, name, json_number(cur + 1));
        return json_get(entry, idx);
    }
    return entry;
}
static void apply_state(json_t *state, json_t *result) {
    if (!result || result->type != JSON_OBJECT) return;
    json_t *eff = json_obj_get(result, "state");
    if (!eff || eff->type != JSON_OBJECT) return;
    for (size_t i = 0; i < eff->c.count; i++)
        json_set(state, eff->c.keys[i], json_copy(eff->c.items[i]));
}
static json_t *dispatch(sdu_io_t *io, const char *name, json_t *args) {
    (void)args;
    sc_t *sc = (sc_t *)io->ctx;
    json_t *result = script_next(sc, name);
    apply_state(io->state, result);
    if (result && result->type == JSON_OBJECT) {
        json_t *rs = json_obj_get(result, "raise");
        if (rs && rs->type == JSON_OBJECT) {
            json_t *exc = json_copy(rs);
            json_set(exc, "__raise__", json_copy(json_obj_get(rs, "type")));
            json_obj_del(exc, "type");
            return exc;
        }
        json_t *ret = json_obj_get(result, "ret");
        return ret ? json_copy(ret) : json_null();
    }
    return json_null();
}
static json_t *copy_or_obj(json_t *v) { json_t *o = v ? json_copy(v) : NULL; return o ? o : json_object(); }

static json_t *run_case(const char *func, json_t *in) {
    sdu_io_t io; sc_t sc;
    json_t *state = json_obj_get(in, "state");
    io.call = dispatch; io.trace = json_array();
    io.state = (state && state->type == JSON_OBJECT) ? json_copy(state) : json_object();
    io.ctx = &sc; sc.io = json_obj_get(in, "io"); sc.cursors = json_object();
    json_t *ret = NULL;
    json_t *skipped = NULL;

    if (!strcmp(func, "_saved_home_channel"))
        ret = sdu_saved_home_channel(&io, json_get_str(in, "platform_name", ""));
    else if (!strcmp(func, "_unloaded_home_platforms"))
        ret = sdu_unloaded_home_platforms(&io);
    else if (!strcmp(func, "_unloaded_home_error"))
        ret = json_string(sdu_unloaded_home_error(&io, json_get_str(in, "platform_name", "")));
    else if (!strcmp(func, "_note_unloaded_homes")) {
        json_t *sk_in = json_obj_get(in, "skipped");
        if (sk_in && sk_in->type == JSON_ARRAY) {
            skipped = json_copy(sk_in);
            sdu_note_unloaded_homes(&io, json_obj_get(in, "names"), skipped);
        } else {
            /* skipped is None: the reference computes no error at all */
            sdu_note_unloaded_homes(&io, json_obj_get(in, "names"), NULL);
        }
        ret = json_null();
    }
    else if (!strcmp(func, "moved_platform_hint"))
        ret = sdu_moved_platform_hint(&io, json_get_str(in, "platform_name", ""));
    else if (!strcmp(func, "_primary_registration"))
        ret = sdu_primary_registration(&io, json_get_str(in, "platform_key", ""));
    else if (!strcmp(func, "_moved_platform_ref"))
        ret = sdu_moved_platform_ref(&io, json_get_str(in, "platform_key", ""), json_get_str(in, "ref", ""));
    else {
        ret = json_object(); json_set(ret, "error", json_string("unknown func"));
    }

    json_t *out = json_object();
    json_set(out, "ret", ret ? ret : json_null());
    json_set(out, "trace", json_copy(io.trace));
    json_set(out, "state", json_copy(io.state));
    if (skipped) json_set(out, "skipped", json_copy(skipped));
    json_free(io.trace); json_free(io.state); json_free(sc.cursors);
    if (skipped) json_free(skipped);
    return out;
}

int main(void) {
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    char line[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        if (line[0] != '{') continue;
        char *err = NULL;
        json_t *rec = json_parse(line, &err);
        if (!rec) { free(err); continue; }
        const char *func = json_get_str(rec, "func", "");
        json_t *in = json_obj_get(rec, "in");
        if (!in) in = json_object();
        json_t *out = run_case(func, in);
        json_t *lo = json_object();
        json_set(lo, "func", json_string(func));
        json_set(lo, "in", json_copy(in));
        json_set(lo, "out", out);
        char *ser = json_serialize(lo);
        printf("%s\n", ser ? ser : "{}");
        free(ser); json_free(lo); json_free(rec);
    }
    return 0;
}
