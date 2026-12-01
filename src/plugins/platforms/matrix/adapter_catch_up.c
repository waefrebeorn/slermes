/*
 * adapter_catch_up.c -- real C11 port of upstream Hermes
 *   plugins/platforms/matrix/adapter_catch_up.py (238 lines): the opt-in Matrix
 *   startup-replay surface that is pure and synchronously testable.
 *
 * PoP: hmcu_resolve_catch_up_window    @ plugins/platforms/matrix/adapter_catch_up.py:resolve_catch_up_window
 * PoP: hmcu_load_since                 @ plugins/platforms/matrix/adapter_catch_up.py:load_since
 * PoP: hmcu_joined_since_checkpoint    @ plugins/platforms/matrix/adapter_catch_up.py:_joined_since_checkpoint
 * PoP: hmcu_select_catch_up_ids        @ plugins/platforms/matrix/adapter_catch_up.py:select_catch_up_ids
 * PoP: hmcu_rate_limited               @ plugins/platforms/matrix/adapter_catch_up.py:_rate_limited
 * PoP: hmcu_cursor_rejected            @ plugins/platforms/matrix/adapter_catch_up.py:_cursor_rejected
 * PoP: hmcu_init                       @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.__init__
 * PoP: hmcu_start_connect              @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.start_connect
 * PoP: hmcu_take_exemption             @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.take_exemption
 * PoP: hmcu_count_skip                 @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.count_skip
 * PoP: hmcu_report_initial_sync        @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.report_initial_sync
 * PoP: hmcu_flush_backlog              @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.flush_backlog
 * PoP: hmcu_log_skips                  @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp._log_skips
 * PoP: hmcu_prepare_store              @ plugins/platforms/matrix/adapter_catch_up.py:MatrixCatchUp.prepare_store
 *
 * NOT PORTED (and deliberately not faked):
 *  - persistent_sync_store (adapter_catch_up.py:11-44) subclasses
 *    mautrix.client.state_store.MemorySyncStore. mautrix is not a dependency of
 *    this tree, so prepare_store() reaches it through the "persistent_sync_store"
 *    seam and the harness/oracle stub it. The subclass body (put_next_batch
 *    checkpointing, atomic replace, the two one-shot I/O-failure warnings) is NOT
 *    translated here.
 *  - MatrixCatchUp.initial_sync / _since_sync (adapter_catch_up.py:196-238) are
 *    `async`, need a live mautrix client, asyncio.sleep and a homeserver, and
 *    are listed as an explicit TODO block at the bottom of this file.
 *
 * Every collaborator (checkpoint text read, checkpoint unlink, persistent store
 * construction) enters through the ONE universal seam hmcu_call(). The harness
 * wires it to a recording stub fed the case's scripted results (in.io);
 * tests/oracle_matrix_catch_up.py installs recording stubs that emit the
 * identical {"name","args","ret"} events from the SAME scripts. logger.* calls
 * are RECORDED (rendered text, always None) instead of scripted: logging cannot
 * fail in Python, so a log record is a decision, not an injected dependency.
 *
 * Representation contract (shared with tests/oracle_matrix_catch_up.py):
 *  - NULL json_t* == Python None; a JSON_NULL node is a real null VALUE.
 *  - An exception is {"__raise__": cls, "message": str(exc)}; a scripted raise
 *    round-trips verbatim when it escapes a drive.
 *  - A scripted exception ARGUMENT is {"type": "<ClassName>", "attrs": {...}}.
 *  - logger.* seams record the RENDERED message {"message": "<fmt % args>"}; the
 *    text IS the contract here (_log_skips names the knob the operator must turn).
 *  - Sets emit as sorted arrays; non-finite numbers ride libjson's
 *    "Infinity"/"-Infinity"/"NaN" spelling, which Python's json module also parses.
 *
 * Documented deviations from the reference, all on malformed input only:
 *  - str.strip()/str.casefold() are ASCII-only (no U+00DF -> "ss", no U+00A0
 *    space); the reference is Unicode-aware.
 *  - a non-object "extra"/"sync_data"/timeline/event sub-object is treated as an
 *    empty mapping instead of raising AttributeError (the reference crashes:
 *    there is no behaviour to match).
 *  - libjson has no int/float distinction, so isinstance(x, int) is "a number
 *    whose value is integral" and str(<number>) uses %.17g (Python prints "5"
 *    for an int and "5.0" for a float). Fixtures use int literals for
 *    http_status/state_key.
 *  - int(<huge>) saturates instead of producing a Python bignum (the result is
 *    clamped to [0, 86400] immediately after).
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "hermes_matrix_catch_up.h"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── growable text buffer (log rendering, no truncation) ──────────────── */
typedef struct {
    char  *buf;
    size_t len, cap;
} sb_t;

static void sb_init(sb_t *s) {
    s->cap = 256;
    s->len = 0;
    s->buf = malloc(s->cap);
    if (s->buf) s->buf[0] = '\0';
}

static void sb_add(sb_t *s, const char *t) {
    if (!s->buf || !t) return;
    size_t n = strlen(t);
    if (s->len + n + 1 > s->cap) {
        size_t cap = s->cap ? s->cap : 256;
        while (s->len + n + 1 > cap) cap *= 2;
        char *nb = realloc(s->buf, cap);
        if (!nb) return;
        s->buf = nb;
        s->cap = cap;
    }
    memcpy(s->buf + s->len, t, n + 1);
    s->len += n;
}

static void sb_addf(sb_t *s, const char *fmt, ...) {
    char tmp[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    sb_add(s, tmp);
}

static char *sb_take(sb_t *s) {
    char *r = s->buf ? s->buf : strdup("");
    if (!s->buf) s->buf = r;
    s->buf = NULL;
    s->len = s->cap = 0;
    return r;
}

static void sb_free(sb_t *s) {
    free(s->buf);
    s->buf = NULL;
    s->len = s->cap = 0;
}

/* ── value helpers ────────────────────────────────────────────────────── */
static bool hmcu_is_raise(const json_t *v) {
    return v && v->type == JSON_OBJECT && json_obj_get(v, "__raise__") != NULL;
}

static json_t *hmcu_err(const char *type, const char *message) {
    json_t *e = json_object();
    json_set_hdr(e, "__raise__", type ? type : "RuntimeError");
    json_set_hdr(e, "message", message ? message : "");
    return e;
}

static json_t *hmcu_make_exc(const json_t *spec) {
    return hmcu_err(json_get_str(spec, "type", "RuntimeError"),
                    json_get_str(spec, "message", ""));
}

static bool hmcu_is_null(const json_t *v) { return !v || v->type == JSON_NULL; }

static bool hmcu_truthy(const json_t *v) {
    if (hmcu_is_null(v)) return false;
    switch (v->type) {
        case JSON_BOOL:   return v->bool_val;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY:
        case JSON_OBJECT: return v->c.count > 0;
        default:          return false;
    }
}

static const char *hmcu_str(const json_t *v) {
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static double hmcu_num(const json_t *v) {
    return (v && v->type == JSON_NUMBER) ? v->num_val : 0.0;
}

static const json_t *hmcu_get(const json_t *obj, const char *key) {
    return (obj && obj->type == JSON_OBJECT) ? json_obj_get(obj, key) : NULL;
}

static char *hmcu_strdup(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    char *o = malloc(n + 1);
    if (o) memcpy(o, s, n + 1);
    return o;
}

/* str(x) for the handful of JSON shapes the reference stringifies. */
static char *hmcu_py_str(const json_t *v, const char *absent) {
    if (!v) return hmcu_strdup(absent ? absent : "");
    switch (v->type) {
        case JSON_NULL: return hmcu_strdup("None");
        case JSON_BOOL: return hmcu_strdup(v->bool_val ? "True" : "False");
        case JSON_STRING: return hmcu_strdup(v->str_val);
        case JSON_NUMBER: {
            char tmp[64];
            if (v->num_val == (double)(long long)v->num_val)
                snprintf(tmp, sizeof tmp, "%.0f", v->num_val);
            else
                snprintf(tmp, sizeof tmp, "%.17g", v->num_val);
            return hmcu_strdup(tmp);
        }
        default: return hmcu_strdup(absent ? absent : "");
    }
}

/* str.strip().casefold() -- ASCII (see the deviations note). */
static char *hmcu_norm(const char *s) {
    if (!s) s = "";
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *o = malloc(n + 1);
    if (!o) return hmcu_strdup("");
    for (size_t i = 0; i < n; i++) o[i] = (char)tolower((unsigned char)s[i]);
    o[n] = '\0';
    return o;
}

static bool hmcu_norm_eq(const char *a, const char *b) {
    char *na = hmcu_norm(a), *nb = hmcu_norm(b);
    bool eq = na && nb && strcmp(na, nb) == 0;
    free(na);
    free(nb);
    return eq;
}

/* Python's int(x) exceptions, split the way the reference catches them. */
typedef enum {
    HM_INT_OK = 0,
    HM_INT_TYPE,      /* TypeError   */
    HM_INT_VALUE,     /* ValueError  */
    HM_INT_OVERFLOW   /* OverflowError */
} hm_int_status;

static hm_int_status hmcu_parse_int_text(const char *s, long long *out) {
    while (*s && isspace((unsigned char)*s)) s++;
    int neg = 0;
    if (*s == '+' || *s == '-') { neg = (*s == '-'); s++; }
    double d = 0.0;
    int any = 0, last_digit = 0;
    for (; *s; s++) {
        if (*s == '_') {
            if (!last_digit) return HM_INT_VALUE;   /* "_1" / "1__0" / "1_" */
            last_digit = 0;
            continue;
        }
        if (*s >= '0' && *s <= '9') {
            d = d * 10.0 + (double)(*s - '0');
            if (d > 1.0e18) d = 1.0e18;             /* saturate; clamped to 86400 later */
            any = 1;
            last_digit = 1;
            continue;
        }
        break;
    }
    if (!any || !last_digit) return HM_INT_VALUE;
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s) return HM_INT_VALUE;
    *out = (long long)(neg ? -d : d);
    return HM_INT_OK;
}

static hm_int_status hmcu_py_int(const json_t *v, long long *out) {
    if (hmcu_is_null(v)) return HM_INT_TYPE;
    switch (v->type) {
        case JSON_BOOL:
            *out = v->bool_val ? 1 : 0;
            return HM_INT_OK;
        case JSON_NUMBER:
            if (isnan(v->num_val)) return HM_INT_VALUE;
            if (isinf(v->num_val)) return HM_INT_OVERFLOW;
            if (v->num_val >= 9.0e18) *out = (long long)9.0e18;
            else if (v->num_val <= -9.0e18) *out = -(long long)9.0e18;
            else *out = (long long)v->num_val;
            return HM_INT_OK;
        case JSON_STRING:
            return hmcu_parse_int_text(v->str_val ? v->str_val : "", out);
        default:
            return HM_INT_TYPE;
    }
}

static bool hmcu_is_int_like(const json_t *v) {
    /* libjson cannot tell 404 from 404.0; treat an integral number as int. */
    return v && v->type == JSON_NUMBER && !isnan(v->num_val) && !isinf(v->num_val) &&
           v->num_val == (double)(long long)v->num_val;
}

/* ── the one universal seam ───────────────────────────────────────────── */
static json_t *hmcu_call(hmcu_ctx_t *ctx, const char *name, json_t *args) {
    json_t *ev = json_object();
    json_set_hdr(ev, "name", name);
    json_set(ev, "args", args ? args : json_object());
    const json_t *entry = ctx->io ? json_obj_get(ctx->io, name) : NULL;
    const json_t *used = entry;
    json_t *ret = NULL;
    char msg[256];
    if (!entry) {
        snprintf(msg, sizeof msg, "no script for %s", name);
        ret = hmcu_err("RuntimeError", msg);
    } else if (entry->type == JSON_ARRAY) {
        size_t idx = (size_t)json_get_num(ctx->cursors, name, 0);
        if (idx >= json_len(entry)) {
            snprintf(msg, sizeof msg, "script exhausted for %s", name);
            ret = hmcu_err("RuntimeError", msg);
        } else {
            json_set(ctx->cursors, name, json_number((double)(idx + 1)));
            used = json_get(entry, idx);
        }
    }
    if (!ret) {
        if (used && used->type == JSON_OBJECT && json_get_bool(used, "__script__", false)) {
            json_t *raise = json_obj_get(used, "raise");
            if (raise && raise->type == JSON_OBJECT) {
                ret = hmcu_make_exc(raise);
            } else {
                json_t *r = json_obj_get(used, "ret");
                ret = r ? json_copy(r) : json_null();
            }
        } else {
            ret = used ? json_copy(used) : json_null();
        }
    }
    json_set(ev, "ret", json_copy(ret));
    json_append(ctx->trace, ev);
    return ret;
}

/* logger.<level>(rendered_message) -- the text is part of the contract.
 *
 * A log RECORD is not an injected dependency: in Python logging never fails and
 * always returns None, so it is recorded unconditionally instead of demanding a
 * fixture script (unlike the real seams above). */
static json_t *hmcu_log(hmcu_ctx_t *ctx, const char *level, const char *msg) {
    char name[32];
    snprintf(name, sizeof name, "logger.%s", level);
    json_t *ev = json_object();
    json_set_hdr(ev, "name", name);
    json_t *a = json_object();
    json_set_hdr(a, "message", msg ? msg : "");
    json_set(ev, "args", a);
    json_set(ev, "ret", json_null());
    json_append(ctx->trace, ev);
    return json_null();
}

/* A raise escaping the ported frame: the reference's `except` families. */
static bool hmcu_is_oserror(const json_t *r) {
    const char *cls = json_get_str(r, "__raise__", "");
    static const char *const kOS[] = {
        "OSError", "IOError", "FileNotFoundError", "PermissionError",
        "IsADirectoryError", "NotADirectoryError", "FileExistsError",
        "InterruptedError", "BlockingIOError", "OSErrorGroup",
    };
    for (size_t i = 0; i < sizeof kOS / sizeof kOS[0]; i++)
        if (strcmp(cls, kOS[i]) == 0) return true;
    return false;
}

static bool hmcu_is_valueerror(const json_t *r) {
    const char *cls = json_get_str(r, "__raise__", "");
    static const char *const kV[] = {"ValueError", "UnicodeError", "UnicodeDecodeError",
                                     "UnicodeEncodeError", "JSONDecodeError"};
    for (size_t i = 0; i < sizeof kV / sizeof kV[0]; i++)
        if (strcmp(cls, kV[i]) == 0) return true;
    return false;
}

/* pathlib: store_dir / "sync_token.json" (PurePosixPath semantics). */
static char *hmcu_join_path(const char *dir, const char *name) {
    if (!dir || !*dir) return hmcu_strdup(name);
    size_t d = strlen(dir);
    if (dir[d - 1] == '/') {
        sb_t s;
        sb_init(&s);
        sb_add(&s, dir);
        sb_add(&s, name);
        return sb_take(&s);
    }
    sb_t s;
    sb_init(&s);
    sb_add(&s, dir);
    sb_add(&s, "/");
    sb_add(&s, name);
    return sb_take(&s);
}

/* ── resolve_catch_up_window ──────────────────────────────────────────── */
json_t *hmcu_resolve_catch_up_window(hmcu_ctx_t *ctx, const json_t *args) {
    const json_t *extra = hmcu_get(args, "extra");
    const json_t *v = hmcu_get(extra, "catch_up_window_seconds");
    long long iv = 0;
    hm_int_status st = v ? hmcu_py_int(v, &iv) : HM_INT_OK;   /* .get(key, 0) */
    if (st != HM_INT_OK) {
        json_t *lr = hmcu_log(ctx, "warning", "Matrix: invalid catch_up_window_seconds; using 0");
        json_free(lr);
        return json_number(0);
    }
    if (iv < 0) iv = 0;
    if (iv > 86400) iv = 86400;
    return json_number((double)iv);
}

/* ── load_since ───────────────────────────────────────────────────────── */
static bool hmcu_user_id_match(const json_t *stored, const char *user_id) {
    if (hmcu_is_null(stored) && !user_id) return true;      /* None == None */
    if (stored && stored->type == JSON_STRING && user_id) return strcmp(stored->str_val, user_id) == 0;
    return false;
}

json_t *hmcu_load_since(hmcu_ctx_t *ctx, const json_t *args) {
    const char *store_dir = hmcu_str(hmcu_get(args, "store_dir"));
    const char *user_id = hmcu_str(hmcu_get(args, "user_id"));
    char *path = hmcu_join_path(store_dir, "sync_token.json");
    json_t *a = json_object();
    json_set_hdr(a, "path", path);
    json_set_hdr(a, "encoding", "utf-8-sig");
    json_t *r = hmcu_call(ctx, "path.read_text", a);
    json_t *out = NULL;
    if (hmcu_is_raise(r)) {
        if (hmcu_is_oserror(r) || hmcu_is_valueerror(r)) out = json_null();
        else out = json_copy(r);
    } else {
        const char *raw = (r && r->type == JSON_STRING) ? r->str_val : "";
        const unsigned char *p = (const unsigned char *)raw;
        if (p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) raw += 3;   /* utf-8-sig */
        json_t *data = json_parse(raw, NULL);
        if (!data) {
            out = json_null();
        } else {
            const json_t *token = NULL, *saved = NULL;
            if (data->type == JSON_OBJECT) {
                if (hmcu_user_id_match(json_obj_get(data, "user_id"), user_id))
                    token = json_obj_get(data, "next_batch");
                saved = json_obj_get(data, "saved_at");
            }
            if (token && token->type == JSON_STRING && token->str_val && token->str_val[0] &&
                saved && saved->type == JSON_NUMBER) {
                /* `return token, saved_at` -- a 2-tuple. */
                json_t *o = json_array();
                json_append(o, json_string(token->str_val));
                json_append(o, json_number(saved->num_val));
                out = o;
            } else {
                out = json_null();
            }
            json_free(data);
        }
    }
    free(path);
    json_free(r);
    return out;
}

/* ── _joined_since_checkpoint ─────────────────────────────────────────── */
static bool hmcu_joined_impl(const json_t *event, const char *user_id, double saved_at) {
    const char *type = hmcu_str(hmcu_get(event, "type"));
    if (!type || strcmp(type, "m.room.member") != 0) return false;

    char *sk = hmcu_py_str(hmcu_get(event, "state_key"), "");   /* .get("state_key","") */
    bool same_user = hmcu_norm_eq(sk, user_id);
    free(sk);
    if (!same_user) return false;

    const json_t *content = hmcu_get(event, "content");
    const char *membership = hmcu_str(hmcu_get(content, "membership"));
    if (!membership || strcmp(membership, "join") != 0) return false;

    const json_t *unsigned_ = hmcu_get(event, "unsigned");
    const json_t *prev = hmcu_get(unsigned_, "prev_content");
    const char *prev_membership = hmcu_str(hmcu_get(prev, "membership"));
    if (prev_membership && strcmp(prev_membership, "join") == 0) return false;

    double ts = hmcu_num(hmcu_get(event, "origin_server_ts")) / 1000.0;   /* .get(key, 0) */
    return ts >= saved_at - 5;
}

json_t *hmcu_joined_since_checkpoint(hmcu_ctx_t *ctx, const json_t *args) {
    (void)ctx;
    const char *user_id = hmcu_str(hmcu_get(args, "user_id"));
    double saved_at = hmcu_num(hmcu_get(args, "saved_at"));
    return json_bool(hmcu_joined_impl(hmcu_get(args, "event"), user_id, saved_at));
}

/* ── select_catch_up_ids ──────────────────────────────────────────────── */
typedef struct {
    double ts;
    char  *id;
} cand_t;

typedef struct {
    cand_t *v;
    size_t  n, cap;
} cands_t;

static void cands_push(cands_t *a, double ts, const char *id) {
    if (a->n == a->cap) {
        size_t cap = a->cap ? a->cap * 2 : 8;
        cand_t *nv = realloc(a->v, cap * sizeof *nv);
        if (!nv) return;
        a->v = nv;
        a->cap = cap;
    }
    a->v[a->n].ts = ts;
    a->v[a->n].id = hmcu_strdup(id);
    a->n++;
}

static void cands_free(cands_t *a) {
    for (size_t i = 0; i < a->n; i++) free(a->v[i].id);
    free(a->v);
    a->v = NULL;
    a->n = a->cap = 0;
}

/* Python's sorted(list_of_(ts, id), reverse=True): descending on both keys. */
static int cand_cmp_desc(const void *pa, const void *pb) {
    const cand_t *a = (const cand_t *)pa;
    const cand_t *b = (const cand_t *)pb;
    if (a->ts > b->ts) return -1;
    if (a->ts < b->ts) return 1;
    int c = strcmp(a->id, b->id);
    if (c > 0) return -1;
    if (c < 0) return 1;
    return 0;
}

static int str_cmp_asc(const void *pa, const void *pb) {
    return strcmp(*(const char *const *)pa, *(const char *const *)pb);
}

json_t *hmcu_select_catch_up_ids(hmcu_ctx_t *ctx, const json_t *args) {
    const json_t *sync_data = hmcu_get(args, "sync_data");
    double startup_ts = hmcu_num(hmcu_get(args, "startup_ts"));
    double window = hmcu_num(hmcu_get(args, "window"));
    double saved_at = hmcu_num(hmcu_get(args, "saved_at"));
    const char *user_id = hmcu_str(hmcu_get(args, "user_id"));
    long long cap_ll = 20;
    const json_t *cap_node = hmcu_get(args, "cap");
    if (cap_node) (void)hmcu_py_int(cap_node, &cap_ll);
    if (cap_ll < 0) cap_ll = 0;
    size_t cap = (size_t)cap_ll;

    double oldest = startup_ts - window;
    if (saved_at - 5 > oldest) oldest = saved_at - 5;   /* max(startup_ts-window, saved_at-5) */

    const json_t *join = hmcu_get(hmcu_get(sync_data, "rooms"), "join");
    cands_t all = {0}, limited = {0};
    bool overflow = false;
    char *unorm = hmcu_norm(user_id);

    size_t nrooms = (join && join->type == JSON_OBJECT) ? join->c.count : 0;
    for (size_t ri = 0; ri < nrooms; ri++) {
        const char *room = join->c.keys[ri];
        const json_t *data = join->c.items[ri];
        const json_t *timeline = hmcu_get(data, "timeline");
        if (hmcu_truthy(hmcu_get(timeline, "limited"))) cands_push(&limited, 0.0, room);
        const json_t *events = hmcu_get(timeline, "events");
        const json_t *state_events = hmcu_get(hmcu_get(data, "state"), "events");

        /* Own-join rooms are dropped whole: the room's own history is not a
         * reply to the operator who just joined it. */
        bool own_join = false;
        for (int pass = 0; pass < 2 && !own_join; pass++) {
            const json_t *arr = pass ? state_events : events;
            size_t n = (arr && arr->type == JSON_ARRAY) ? arr->c.count : 0;
            for (size_t i = 0; i < n; i++) {
                if (hmcu_joined_impl(arr->c.items[i], user_id, saved_at)) { own_join = true; break; }
            }
        }
        if (own_join) continue;

        cands_t roomc = {0};
        size_t nev = (events && events->type == JSON_ARRAY) ? events->c.count : 0;
        for (size_t i = 0; i < nev; i++) {
            const json_t *ev = events->c.items[i];
            const char *type = hmcu_str(hmcu_get(ev, "type"));
            if (!type) continue;
            if (strcmp(type, "m.room.message") != 0 && strcmp(type, "m.room.encrypted") != 0) continue;
            const json_t *eid = hmcu_get(ev, "event_id");
            if (!hmcu_truthy(eid) || eid->type != JSON_STRING) continue;
            char *snorm = hmcu_norm(hmcu_str(hmcu_get(ev, "sender")));
            bool not_self = strcmp(snorm, unorm) != 0;
            free(snorm);
            if (!not_self) continue;
            double ts = hmcu_num(hmcu_get(ev, "origin_server_ts")) / 1000.0;
            if (oldest <= ts && ts < startup_ts - 5) cands_push(&roomc, ts, eid->str_val);
        }
        if (roomc.n > cap) overflow = true;
        if (roomc.n > 1) qsort(roomc.v, roomc.n, sizeof *roomc.v, cand_cmp_desc);
        size_t keep = roomc.n < cap ? roomc.n : cap;
        for (size_t i = 0; i < keep; i++) cands_push(&all, roomc.v[i].ts, roomc.v[i].id);
        cands_free(&roomc);
    }
    free(unorm);

    if (limited.n) {
        sb_t s;
        sb_init(&s);
        sb_add(&s, "Matrix: limited catch-up timelines (gaps not recovered): ");
        for (size_t i = 0; i < limited.n; i++) {
            if (i) sb_add(&s, ", ");
            sb_add(&s, limited.v[i].id);
        }
        char *msg = sb_take(&s);
        json_t *lr = hmcu_log(ctx, "info", msg);
        if (hmcu_is_raise(lr)) { free(msg); cands_free(&limited); cands_free(&all); return lr; }
        json_free(lr);
        free(msg);
    }
    if (overflow || all.n > 100) {
        sb_t s;
        sb_init(&s);
        sb_addf(&s, "Matrix: catch-up overflow; keeping newest %lld per room and 100 overall",
                (long long)cap);
        char *msg = sb_take(&s);
        json_t *lr = hmcu_log(ctx, "info", msg);
        if (hmcu_is_raise(lr)) { free(msg); cands_free(&limited); cands_free(&all); return lr; }
        json_free(lr);
        free(msg);
    }
    cands_free(&limited);

    if (all.n > 1) qsort(all.v, all.n, sizeof *all.v, cand_cmp_desc);
    size_t take = all.n < 100 ? all.n : 100;
    char **ids = malloc((take ? take : 1) * sizeof *ids);
    size_t nids = 0;
    for (size_t i = 0; i < take; i++) ids[nids++] = all.v[i].id;
    if (nids > 1) qsort(ids, nids, sizeof *ids, str_cmp_asc);
    json_t *out = json_array();
    const char *prev = NULL;
    for (size_t i = 0; i < nids; i++) {
        if (prev && strcmp(prev, ids[i]) == 0) continue;   /* set() */
        json_append(out, json_string(ids[i]));
        prev = ids[i];
    }
    free(ids);
    cands_free(&all);
    return out;
}

/* ── _rate_limited / _cursor_rejected ─────────────────────────────────── */
static const json_t *hmcu_exc_attr(const json_t *exc, const char *key) {
    const json_t *attrs = hmcu_get(exc, "attrs");
    const json_t *v = hmcu_get(attrs, key);
    if (v) return v;
    return hmcu_get(exc, key);
}

/* Python's str.upper() == on ASCII (errcode.upper() == "M_LIMIT_EXCEEDED"). */
static bool hmcu_ascii_ieq(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool hmcu_rate_limited_impl(const json_t *exc) {
    const json_t *status = hmcu_exc_attr(exc, "http_status");
    if (status && status->type == JSON_NUMBER && status->num_val == 429.0) return true;
    const json_t *errcode = hmcu_exc_attr(exc, "errcode");
    if (errcode && errcode->type == JSON_STRING && errcode->str_val &&
        hmcu_ascii_ieq(errcode->str_val, "M_LIMIT_EXCEEDED")) return true;
    return false;
}

json_t *hmcu_rate_limited(hmcu_ctx_t *ctx, const json_t *args) {
    (void)ctx;
    return json_bool(hmcu_rate_limited_impl(hmcu_get(args, "exc")));
}

json_t *hmcu_cursor_rejected(hmcu_ctx_t *ctx, const json_t *args) {
    (void)ctx;
    const json_t *exc = hmcu_get(args, "exc");
    const char *cls = hmcu_str(hmcu_get(exc, "type"));
    if (cls && (strcmp(cls, "ValueError") == 0 || strcmp(cls, "UnicodeError") == 0 ||
                strcmp(cls, "UnicodeDecodeError") == 0 || strcmp(cls, "JSONDecodeError") == 0))
        return json_bool(true);
    const json_t *status = hmcu_exc_attr(exc, "http_status");
    if (status && hmcu_is_int_like(status) && status->num_val >= 400.0 && status->num_val < 500.0)
        return json_bool(!hmcu_rate_limited_impl(exc));
    return json_bool(false);
}

/* ── module constants ─────────────────────────────────────────────────── */
json_t *hmcu_constants(hmcu_ctx_t *ctx, const json_t *args) {
    (void)ctx;
    (void)args;
    json_t *out = json_object();
    json_t *skips = json_array();
    json_append(skips, json_number(0));
    json_append(skips, json_number(0.0));
    json_append(skips, json_number(INFINITY));
    json_set(out, "no_grace_skips", skips);
    json_t *delays = json_array();
    json_append(delays, json_number(2));
    json_append(delays, json_number(4));
    json_append(delays, json_number(8));
    json_set(out, "retry_delays", delays);
    return out;
}

/* ── MatrixCatchUp state machine ──────────────────────────────────────── */
typedef struct {
    long      window;
    char    **exempt;
    size_t    nexempt;
    long long skipped;
    double    oldest, newest;
    bool      backlog_open, active;
} cstate_t;

static void cstate_free(cstate_t *s) {
    for (size_t i = 0; i < s->nexempt; i++) free(s->exempt[i]);
    free(s->exempt);
    s->exempt = NULL;
    s->nexempt = 0;
}

static void cstate_load(hmcu_ctx_t *ctx, const json_t *args, cstate_t *s) {
    memset(s, 0, sizeof *s);
    s->newest = INFINITY;
    const json_t *st = ctx->state;
    const json_t *w = hmcu_get(st, "window");
    if (!w) w = hmcu_get(args, "window");
    s->window = (long)hmcu_num(w);

    const json_t *ex = hmcu_get(st, "exempt");
    if (ex && ex->type == JSON_ARRAY) {
        /* A Python set: duplicates collapse. */
        for (size_t i = 0; i < ex->c.count; i++) {
            const char *id = hmcu_str(ex->c.items[i]);
            if (!id) continue;
            bool dup = false;
            for (size_t j = 0; j < s->nexempt; j++)
                if (strcmp(s->exempt[j], id) == 0) { dup = true; break; }
            if (dup) continue;
            s->exempt = realloc(s->exempt, (s->nexempt + 1) * sizeof *s->exempt);
            s->exempt[s->nexempt++] = hmcu_strdup(id);
        }
    }
    const json_t *sk = hmcu_get(st, "skips");
    if (sk && sk->type == JSON_ARRAY && sk->c.count == 3) {
        s->skipped = (long long)hmcu_num(json_get(sk, 0));
        s->oldest = hmcu_num(json_get(sk, 1));
        s->newest = hmcu_num(json_get(sk, 2));
    }
    s->backlog_open = hmcu_truthy(hmcu_get(st, "backlog_open"));
    s->active = hmcu_truthy(hmcu_get(st, "active"));
}

static void cstate_store(hmcu_ctx_t *ctx, cstate_t *s) {
    json_t *o = json_object();
    json_set(o, "window", json_number((double)s->window));
    json_t *ex = json_array();
    if (s->nexempt > 1) qsort(s->exempt, s->nexempt, sizeof *s->exempt, str_cmp_asc);
    for (size_t i = 0; i < s->nexempt; i++) json_append(ex, json_string(s->exempt[i]));
    json_set(o, "exempt", ex);
    json_t *sk = json_array();
    json_append(sk, json_number((double)s->skipped));
    json_append(sk, json_number(s->oldest));
    json_append(sk, json_number(s->newest));
    json_set(o, "skips", sk);
    json_set(o, "backlog_open", json_bool(s->backlog_open));
    json_set(o, "active", json_bool(s->active));
    json_free(ctx->state);
    ctx->state = o;
}

static void cstate_add_exempt(cstate_t *s, const char *id) {
    for (size_t i = 0; i < s->nexempt; i++)
        if (strcmp(s->exempt[i], id) == 0) return;   /* set() */
    s->exempt = realloc(s->exempt, (s->nexempt + 1) * sizeof *s->exempt);
    s->exempt[s->nexempt++] = hmcu_strdup(id);
}

json_t *hmcu_init(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

json_t *hmcu_start_connect(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    s.skipped = 0;          /* _NO_GRACE_SKIPS */
    s.oldest = 0.0;
    s.newest = INFINITY;
    s.nexempt = 0;          /* _exempt.clear() */
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

json_t *hmcu_take_exemption(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    const char *id = hmcu_str(hmcu_get(args, "event_id"));
    if (!id) id = "";
    bool exempt = false;
    for (size_t i = 0; i < s.nexempt; i++) {
        if (strcmp(s.exempt[i], id) == 0) {
            exempt = true;
            free(s.exempt[i]);
            for (size_t j = i + 1; j < s.nexempt; j++) s.exempt[j - 1] = s.exempt[j];
            s.nexempt--;
            break;
        }
    }
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_bool(exempt);
}

json_t *hmcu_count_skip(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    double age = hmcu_num(hmcu_get(args, "age"));
    s.skipped += 1;
    if (age > s.oldest) s.oldest = age;     /* max */
    if (age < s.newest) s.newest = age;     /* min */
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

/* One WARNING for the startup-grace drops counted since the last summary. */
static json_t *cstate_log_skips(hmcu_ctx_t *ctx, cstate_t *s, const char *phase) {
    if (s->skipped) {
        sb_t b;
        sb_init(&b);
        sb_add(&b, "Matrix: ");
        sb_add(&b, phase ? phase : "");
        sb_addf(&b, " skipped %lld message(s) older than startup (oldest %llds, newest %llds before); ",
                s->skipped, (long long)s->oldest, (long long)s->newest);
        if (s->window) {
            sb_addf(&b, "those outside catch_up_window_seconds (%lds), before the saved sync "
                        "checkpoint, or over the replay cap were not delivered", s->window);
        } else {
            sb_add(&b, "any sent while the gateway was offline were not delivered; set "
                       "platforms.matrix.extra.catch_up_window_seconds to answer them after a restart");
        }
        char *msg = sb_take(&b);
        json_t *r = hmcu_log(ctx, "warning", msg);
        free(msg);
        if (hmcu_is_raise(r)) return r;
        json_free(r);
    }
    s->skipped = 0;
    s->oldest = 0.0;
    s->newest = INFINITY;
    return NULL;
}

json_t *hmcu_log_skips(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    const char *phase = hmcu_str(hmcu_get(args, "phase"));
    json_t *r = cstate_log_skips(ctx, &s, phase);
    cstate_store(ctx, &s);
    cstate_free(&s);
    return r ? r : json_null();
}

json_t *hmcu_report_initial_sync(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    json_t *r = cstate_log_skips(ctx, &s, "initial sync");
    if (r) { cstate_store(ctx, &s); cstate_free(&s); return r; }
    s.backlog_open = hmcu_truthy(hmcu_get(args, "encrypted"));
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

json_t *hmcu_flush_backlog(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    if (s.backlog_open) {
        s.backlog_open = false;
        json_t *r = cstate_log_skips(ctx, &s, "decrypted backlog");
        if (r) { cstate_store(ctx, &s); cstate_free(&s); return r; }
    }
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

/* A send-only adapter never reads, advances or removes the checkpoint. */
json_t *hmcu_prepare_store(hmcu_ctx_t *ctx, const json_t *args) {
    cstate_t s;
    cstate_load(ctx, args, &s);
    bool inbound = hmcu_truthy(hmcu_get(args, "inbound"));
    const char *store_dir = hmcu_str(hmcu_get(args, "store_dir"));
    const char *user_id = hmcu_str(hmcu_get(args, "user_id"));
    s.active = (s.window != 0) && inbound;
    if (s.active) {
        json_t *a = json_object();
        json_set_hdr(a, "store_dir", store_dir ? store_dir : "");
        json_set_hdr(a, "user_id", user_id ? user_id : "");
        json_t *r = hmcu_call(ctx, "persistent_sync_store", a);   /* mautrix: see NOT PORTED */
        if (hmcu_is_raise(r)) { cstate_store(ctx, &s); cstate_free(&s); return r; }
        json_free(r);
        cstate_store(ctx, &s);
        cstate_free(&s);
        return json_null();
    }
    if (!inbound) {
        cstate_store(ctx, &s);
        cstate_free(&s);
        return json_null();
    }
    char *path = hmcu_join_path(store_dir, "sync_token.json");
    json_t *a = json_object();
    json_set_hdr(a, "path", path);
    char *exc_msg = NULL;
    json_t *exists = hmcu_call(ctx, "store.exists", json_copy(a));
    if (hmcu_is_raise(exists)) {
        if (!hmcu_is_oserror(exists)) {          /* only OSError is caught by the reference */
            free(path);
            json_free(a);
            cstate_store(ctx, &s);
            cstate_free(&s);
            return exists;
        }
        exc_msg = hmcu_strdup(json_get_str(exists, "message", ""));
        json_free(exists);
    } else if (!hmcu_truthy(exists)) {
        json_free(exists);
    } else {
        json_free(exists);
        json_t *un = hmcu_call(ctx, "store.unlink", json_copy(a));
        if (hmcu_is_raise(un)) {
            if (!hmcu_is_oserror(un)) {
                free(path);
                json_free(a);
                cstate_store(ctx, &s);
                cstate_free(&s);
                return un;
            }
            exc_msg = hmcu_strdup(json_get_str(un, "message", ""));
            json_free(un);
        } else {
            json_free(un);
        }
    }
    if (exc_msg) {                                /* except OSError as exc: warn */
        sb_t b;
        sb_init(&b);
        sb_add(&b, "Matrix: could not remove disabled catch-up checkpoint ");
        sb_add(&b, path);
        sb_add(&b, " (re-enabling catch-up may repeat messages): ");
        sb_add(&b, exc_msg);
        char *msg = sb_take(&b);
        json_t *lr = hmcu_log(ctx, "warning", msg);
        free(msg);
        free(exc_msg);
        if (hmcu_is_raise(lr)) {
            free(path);
            json_free(a);
            cstate_store(ctx, &s);
            cstate_free(&s);
            return lr;
        }
        json_free(lr);
    }
    free(path);
    json_free(a);
    cstate_store(ctx, &s);
    cstate_free(&s);
    return json_null();
}

/*
 * TODO(catch-up async surface) -- NOT PORTED, do not fake:
 *   adapter_catch_up.py:196-213  MatrixCatchUp.initial_sync
 *       load_since() when active, then _since_sync(token) or a tokenless
 *       client.sync(timeout=10000, full_state=True); joined_rooms.clear()/
 *       update(await client.get_joined_rooms()) with its except-Exception
 *       warning, then self._exempt = select_catch_up_ids(...).
 *   adapter_catch_up.py:215-238  MatrixCatchUp._since_sync
 *       retry loop over _RETRY_DELAYS=(2,4,8) with await sleep(), _cursor_rejected
 *       -> tokenless fallback, CatchUpRateLimited after the last throttle.
 *   Both need a live mautrix client + asyncio; the pure decisions they make
 *   (_rate_limited / _cursor_rejected / select_catch_up_ids / load_since) ARE
 *   ported above and gated.
 *   adapter_catch_up.py:11-44 persistent_sync_store also stays upstream-only:
 *   it subclasses mautrix.client.state_store.MemorySyncStore.
 */
