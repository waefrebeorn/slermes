/* t_port_matrix_catch_up.c -- harness for the Matrix catch-up port
 * (src/plugins/platforms/matrix/adapter_catch_up.c).
 *
 * Reads JSON LINES from stdin: {"op": <name>, "in": {"args":{...},
 * "state":{...}, "io":{...}}}.
 * Emits one JSON LINE per case: {"op", "in", "out"} where out captures the
 * ordered seam events {"name","args","ret"} in "trace", the final return
 * ("ret") and the state-machine echo ("state"). The echoed "in" is the
 * ORIGINAL input.
 *
 * Scripted I/O lives in in.io: a map seam-name -> result (plain value, a
 * call-order LIST, or {"__script__":true,"ret"/"raise":...}). A missing or
 * exhausted script is a fail-closed RuntimeError on both sides.
 *
 * The port .c is #included directly by area-qualified path (libjson only).
 */
#include "plugins/platforms/matrix/adapter_catch_up.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef json_t *(*hmcu_fn_t)(hmcu_ctx_t *, const json_t *);
typedef struct { const char *op; hmcu_fn_t fn; } hmcu_case_t;

static const hmcu_case_t CASES[] = {
    { "resolve_catch_up_window", hmcu_resolve_catch_up_window },
    { "load_since", hmcu_load_since },
    { "_joined_since_checkpoint", hmcu_joined_since_checkpoint },
    { "select_catch_up_ids", hmcu_select_catch_up_ids },
    { "_rate_limited", hmcu_rate_limited },
    { "_cursor_rejected", hmcu_cursor_rejected },
    { "constants", hmcu_constants },
    { "init", hmcu_init },
    { "start_connect", hmcu_start_connect },
    { "take_exemption", hmcu_take_exemption },
    { "count_skip", hmcu_count_skip },
    { "report_initial_sync", hmcu_report_initial_sync },
    { "flush_backlog", hmcu_flush_backlog },
    { "_log_skips", hmcu_log_skips },
    { "prepare_store", hmcu_prepare_store },
};
#define CASE_COUNT (sizeof(CASES) / sizeof(CASES[0]))

static char *read_line(FILE *f) {
    size_t cap = 8192, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    int ch;
    while ((ch = fgetc(f)) != EOF && ch != '\n') {
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        buf[len++] = (char)ch;
    }
    if (ch == EOF && len == 0) { free(buf); return NULL; }
    buf[len] = '\0';
    return buf;
}

int main(void) {
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    json_t *empty_args = json_object();
    char *line;
    while ((line = read_line(stdin)) != NULL) {
        if (!line[0]) { free(line); continue; }
        json_t *rec = json_parse(line, NULL);
        free(line);
        if (!rec || rec->type != JSON_OBJECT) { if (rec) json_free(rec); continue; }
        const char *op = json_get_str(rec, "op", "");
        json_t *in = json_obj_get(rec, "in");
        if (!in || in->type != JSON_OBJECT) in = NULL;
        json_t *out = json_object();

        const hmcu_case_t *tc = NULL;
        for (size_t i = 0; i < CASE_COUNT; i++) {
            if (strcmp(CASES[i].op, op) == 0) { tc = &CASES[i]; break; }
        }
        if (!tc) {
            json_set_hdr(out, "error", "unknown op");
        } else {
            json_t *args = in ? json_obj_get(in, "args") : NULL;
            if (!args || args->type != JSON_OBJECT) args = NULL;
            json_t *state = in ? json_obj_get(in, "state") : NULL;
            hmcu_ctx_t ctx;
            ctx.state = (state && state->type == JSON_OBJECT) ? json_copy(state) : json_object();
            ctx.io = in ? json_obj_get(in, "io") : NULL;
            ctx.cursors = json_object();
            ctx.trace = json_array();
            json_t *ret = tc->fn(&ctx, args ? args : empty_args);
            json_set(out, "ret", ret ? ret : json_null());
            json_set(out, "trace", ctx.trace);
            json_set(out, "state", ctx.state);
            json_free(ctx.cursors);
        }
        json_t *echo = json_object();
        json_set_hdr(echo, "op", op);
        json_set(echo, "in", in ? json_copy(in) : json_null());
        json_set(echo, "out", out);
        char *s = json_serialize(echo);
        if (s) { printf("%s\n", s); free(s); }
        json_free(echo);
        json_free(rec);
    }
    json_free(empty_args);
    return 0;
}
