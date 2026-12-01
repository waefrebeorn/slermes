/*
 * t_port_approval_transport.c — parity harness for
 * src/hermes_cli/approval_transport.c (hermes_cli/approval_transport.py).
 *
 * Reads ONE JSON case per line on stdin (tests/fixtures/approval_transport.jsonl):
 *
 *  {"kind":"validate", "case", "rid","rdig","allowed":[...],
 *   "reqid","digest","choice","value_null":b,
 *   "kind_sel":"decision"|"error"|"nondecision", "completed":n, "deadline":n}
 *    -> {"tag":"atr", ...the same fields..., "out": <failure code|null>}
 *       grades _validate_decision through approval_transport_validate_decision
 *
 *  {"kind":"create", "command","description","pattern_key","pattern_keys":[],
 *   "session_key","surface","allow_session":b,"allow_permanent":b,"timeout_seconds":n}
 *    -> {"allowed_choices":[...], "digest_matches":bool, "request_id_len":32}
 *  {"kind":"respond", <create fields>, "choice":"once"}
 *    -> {"request_id_matches":true,"digest_matches":true,"choice":...}
 *  {"kind":"invoke", <create fields>, "present":"ok_once"|"ok_deny"|
 *   "wrong_type"|"raise"|"stale_id"|"stale_digest"|"bad_choice",
 *   "timeout_seconds":n, "poll_interval":n}
 *    -> {"choice":...,"failure":..., "active_workers_after":0}
 *
 * The validate family is the reference `_validate_decision` contract: the
 * request's identity/digest/choices and the decision's (reqid, digest, choice)
 * are injected verbatim so every branch — timeout, error, invalid type, stale
 * id, stale digest, disallowed choice, valid — is reachable without a clock.
 */
#include "hermes_json.h"
#include "approval_transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *arr_str(json_t *a, size_t i) {
    json_t *e = json_get(a, i);
    return (e && e->type == JSON_STRING) ? e->str_val : "";
}

typedef struct {
    const char *mode;
    int polls_left_before_interrupt;
} present_ctx_t;

static int fake_present(void *vctx, const approval_request_t *req,
                        approval_decision_t **out) {
    present_ctx_t *pc = (present_ctx_t *)vctx;
    if (strcmp(pc->mode, "raise") == 0) return 2;
    if (strcmp(pc->mode, "wrong_type") == 0) return 1;
    const char *choice =
        strcmp(pc->mode, "ok_deny") == 0 ? "deny" :
        strcmp(pc->mode, "bad_choice") == 0 ? "maybe" : "once";
    approval_decision_t *d;
    if (strcmp(pc->mode, "stale_id") == 0) {
        d = approval_request_respond(req, choice);
        free(d->request_id);
        d->request_id = strdup("00000000000000000000000000000000");
    } else if (strcmp(pc->mode, "stale_digest") == 0) {
        d = approval_request_respond(req, choice);
        free(d->request_digest);
        d->request_digest = strdup("deadbeef");
    } else {
        d = approval_request_respond(req, choice);
    }
    *out = d;
    return 0;
}

static void on_poll_count(void *ctx) {
    present_ctx_t *pc = (present_ctx_t *)ctx;
    if (pc->polls_left_before_interrupt > 0) pc->polls_left_before_interrupt--;
}

/* build the request from fixture op fields */
static approval_request_t *mk_req(json_t *c) {
    json_t *pk = json_object_get(c, "pattern_keys");
    const char *pks[16]; size_t n_pk = 0;
    if (pk && pk->type == JSON_ARRAY)
        for (; n_pk < json_len(pk) && n_pk < 16; n_pk++)
            pks[n_pk] = arr_str(pk, n_pk);
    double to = json_get_num(c, "timeout_seconds", 300.0);
    return approval_request_create(
        json_get_str(c, "command", ""), json_get_str(c, "description", ""),
        json_get_str(c, "pattern_key", ""), pks, n_pk,
        json_get_str(c, "session_key", ""), json_get_str(c, "surface", ""),
        json_get_bool(c, "allow_session", 0) ? 1 : 0,
        json_get_bool(c, "allow_permanent", 0) ? 1 : 0, to);
}

/* Force the request's identity/choices to the fixture's values so the
 * validator sees arbitrary rid/digest/choice sets. */
static const char *opt_str(json_t *c, const char *key) {
    json_t *v = json_object_get(c, key);
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static const char **inject_identity(approval_request_t *req, json_t *c, size_t *n_out) {
    const char *rid = opt_str(c, "rid");
    const char *rdig = opt_str(c, "rdig");
    if (rid) { free(req->request_id); req->request_id = strdup(rid); }
    if (rdig) { free(req->digest); req->digest = strdup(rdig); }
    json_t *al = json_object_get(c, "allowed");
    static const char *buf[16];
    size_t n = 0;
    if (al && al->type == JSON_ARRAY) {
        for (; n < json_len(al) && n < 16; n++) buf[n] = arr_str(al, n);
        for (size_t k = 0; k < req->n_allowed_choices; k++) free(req->allowed_choices[k]);
        free(req->allowed_choices);
        req->allowed_choices = malloc((n ? n : 1) * sizeof(char *));
        for (size_t k = 0; k < n; k++) req->allowed_choices[k] = strdup(buf[k]);
        req->n_allowed_choices = n;
    }
    *n_out = n;
    return buf;
}

/* Echo the request-building inputs so a baked row is its own replay: run the
 * harness on tests/fixtures/<area>.jsonl and the output must be byte-identical. */
static void emit_create_inputs(json_t *o, json_t *c) {
    static const char *strs[] = {"command","description","pattern_key","session_key","surface",
                                 "choice","present"};
    for (size_t i = 0; i < sizeof(strs)/sizeof(strs[0]); i++) {
        const char *v = opt_str(c, strs[i]);
        if (v) json_object_set(o, strs[i], json_string(v));
    }
    json_t *pk = json_object_get(c, "pattern_keys");
    if (pk && pk->type == JSON_ARRAY) {
        json_t *arr = json_new_array();
        for (size_t i = 0; i < json_len(pk); i++) json_array_append(arr, json_string(arr_str(pk, i)));
        json_object_set(o, "pattern_keys", arr);
    }
    static const char *bs[] = {"allow_session","allow_permanent"};
    for (size_t i = 0; i < 2; i++) {
        json_t *v = json_object_get(c, bs[i]);
        if (v) json_object_set(o, bs[i], json_bool(v->type == JSON_BOOL ? v->bool_val : 0));
    }
    json_t *to = json_object_get(c, "timeout_seconds");
    if (to && to->type == JSON_NUMBER)
        json_object_set(o, "timeout_seconds", json_number(to->num_val));
}

static void emit_str_array(json_t *o, const char *key, const char **v, size_t n) {
    json_t *arr = json_new_array();
    for (size_t i = 0; i < n; i++) json_array_append(arr, json_string(v[i]));
    json_object_set(o, key, arr);
}

int main(void) {
    char *raw = malloc(1u << 20);
    size_t rl = 0;
    /* read all of stdin; each line is one case */
    size_t got;
    while ((got = fread(raw + rl, 1, (1u << 20) - 1 - rl, stdin)) > 0) {
        rl += got;
        if (rl >= (1u << 20) - 1) break;
    }
    raw[rl] = '\0';

    char *p = raw;
    while (p && *p) {
        char *nl = strchr(p, '\n');
        if (nl) *nl = '\0';
        char *line = p;
        p = nl ? nl + 1 : NULL;
        while (*line == '\r' || *line == ' ') line++;
        if (!*line || line[0] == '#') continue;
        json_t *c = json_parse(line, NULL);
        if (!c || c->type != JSON_OBJECT) {
            if (c) json_free(c);
            printf("{\"kind\":\"unparsed\"}\n");
            continue;
        }
        /* "op" is the case family. The first-pass fixture wrote the family in
         * "kind" (which is also the decision-kind selector), so accept that
         * spelling when it names a family; the emit below always writes "op". */
        const char *kind = json_get_str(c, "op", "");
        if (!*kind) {
            const char *k = json_get_str(c, "kind", "");
            if (strcmp(k, "validate") == 0 || strcmp(k, "create") == 0 ||
                strcmp(k, "respond") == 0 || strcmp(k, "invoke") == 0)
                kind = k;
        }
        json_t *o = json_new_object();

        if (strcmp(kind, "validate") == 0) {
            approval_request_t *req = mk_req(c);
            size_t na = 0;
            const char **allowed = inject_identity(req, c, &na);
            const char *sel = json_get_str(c, "kind", "");
            if (!*sel) sel = json_get_str(c, "kind_sel", "");
            if (!*sel) sel = "decision";
            int value_null = json_get_bool(c, "value_null", 0) ? 1 : 0;
            const char *reqid = json_get_str(c, "reqid", "");
            const char *digest = json_get_str(c, "digest", "");
            const char *choice = json_get_str(c, "choice", "");
            approval_decision_t dec;
            dec.request_id = (char *)(reqid ? reqid : "");
            dec.request_digest = (char *)(digest ? digest : "");
            dec.choice = (char *)(choice ? choice : "");
            /* kind_sel may also arrive as "kind" spelled differently */
            double completed = json_get_num(c, "completed", 0.0);
            double deadline = json_get_num(c, "deadline", 0.0);
            const char *failure = approval_transport_validate_decision(
                sel, value_null ? NULL : &dec, completed, deadline, req);

            json_object_set(o, "tag", json_string("atr"));
            json_object_set(o, "op", json_string("validate"));
            json_object_set(o, "case", json_string(json_get_str(c, "case", "")));
            json_object_set(o, "rid", json_string(req->request_id));
            json_object_set(o, "rdig", json_string(req->digest));
            emit_str_array(o, "allowed", allowed, na);
            json_object_set(o, "reqid", json_string(reqid ? reqid : ""));
            json_object_set(o, "digest", json_string(digest ? digest : ""));
            json_object_set(o, "choice", json_string(choice ? choice : ""));
            json_object_set(o, "value_null", json_bool(value_null));
            json_object_set(o, "kind", json_string(sel));
            json_object_set(o, "completed", json_number(completed));
            json_object_set(o, "deadline", json_number(deadline));
            json_object_set(o, "out", failure ? json_string(failure) : json_null());
            approval_request_free(req);
        } else if (strcmp(kind, "create") == 0 || strcmp(kind, "respond") == 0 ||
                   strcmp(kind, "invoke") == 0) {
            approval_request_t *req = mk_req(c);
            int dm = approval_request_verify_digest(req);
            if (strcmp(kind, "create") == 0) {
                json_t *arr = json_new_array();
                for (size_t k = 0; k < req->n_allowed_choices; k++)
                    json_array_append(arr, json_string(req->allowed_choices[k]));
                json_object_set(o, "tag", json_string("atr_create"));
                json_object_set(o, "op", json_string("create"));
                emit_create_inputs(o, c);
                json_object_set(o, "case", json_string(json_get_str(c, "case", "")));
                json_object_set(o, "allowed_choices", arr);
                json_object_set(o, "digest_matches", json_bool(dm));
                json_object_set(o, "request_id_len", json_int((double)strlen(req->request_id)));
            } else if (strcmp(kind, "respond") == 0) {
                approval_decision_t *d = approval_request_respond(
                    req, json_get_str(c, "choice", ""));
                json_object_set(o, "tag", json_string("atr_respond"));
                json_object_set(o, "op", json_string("respond"));
                emit_create_inputs(o, c);
                json_object_set(o, "case", json_string(json_get_str(c, "case", "")));
                json_object_set(o, "request_id_matches",
                    json_bool(d->request_id && strcmp(d->request_id, req->request_id) == 0));
                json_object_set(o, "digest_matches",
                    json_bool(d->request_digest && strcmp(d->request_digest, req->digest) == 0));
                json_object_set(o, "choice", json_string(d->choice));
                approval_decision_free(d);
            } else {
                present_ctx_t pc;
                memset(&pc, 0, sizeof pc);
                pc.mode = json_get_str(c, "present", "ok_once");
                approval_transport_result_t r = invoke_approval_transport(
                    fake_present, &pc, req,
                    json_get_num(c, "timeout_seconds", 5.0),
                    json_get_num(c, "poll_interval", 0.02),
                    on_poll_count, &pc, NULL, NULL);
                json_object_set(o, "tag", json_string("atr_invoke"));
                json_object_set(o, "op", json_string("invoke"));
                emit_create_inputs(o, c);
                json_object_set(o, "case", json_string(json_get_str(c, "case", "")));
                json_object_set(o, "choice", json_string(r.choice));
                json_object_set(o, "failure", json_string(r.failure));
                json_object_set(o, "active_workers_after",
                                json_int(approval_transport_active_workers()));
            }
            approval_request_free(req);
        } else {
            json_object_set(o, "tag", json_string("unknown"));
            json_object_set(o, "case", json_string(json_get_str(c, "case", "")));
        }
        char *out = json_dumps(o, 0);
        printf("%s\n", out ? out : "{}");
        free(out);
        json_free(o);
        json_free(c);
    }
    free(raw);
    return 0;
}
