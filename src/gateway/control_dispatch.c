/*
 * control_dispatch.c — faithful C11 port of upstream gateway/control_dispatch.py.
 *
 * The module separates POSIX control workers along the hosted producer's
 * callback dependency. The only data-dependent decision in dispatch() is which
 * executor receives the handler: a JSON object whose "verb" is
 * "hosted-producer" is scheduled on the producers pool, everything else (and
 * any parse failure) on the controls pool. close() shuts producers down before
 * controls, with wait=False / cancel_futures=True — not a pure value, so it is
 * documented here rather than exposed as a PoP export.
 *
 * PoP: ctrldisp_is_producer @ gateway/control_dispatch.py:ControlRequestDispatcher.dispatch
 * PoP: ctrldisp_select      @ gateway/control_dispatch.py:ControlRequestDispatcher.dispatch
 */
#include "slermes_json.h"
#include <string.h>
#include "noc_ctrldisp.h"

/* json.loads(raw) except (ValueError, RecursionError) -> None; then
 * isinstance(request, dict) and request.get('verb') == 'hosted-producer'. */
/* 1 = hosted-producer, 2 = cron-fire, 0 = controls */
static int ctrl_verb_kind(const char *raw) {
    int kind = 0;
    json_t *request;
    if (!raw) return 0;
    request = json_parse(raw, NULL);
    if (request && request->type == JSON_OBJECT) {
        json_t *verb = json_obj_get(request, "verb");
        if (verb && verb->type == JSON_STRING && verb->str_val) {
            if (!strcmp(verb->str_val, "hosted-producer")) kind = 1;
            else if (!strcmp(verb->str_val, "cron-fire")) kind = 2;
        }
    }
    json_free(request);
    return kind;
}

static int ctrl_is_producer(const char *raw) {
    if (!raw) return 0;
    json_t *request = json_parse(raw, NULL); /* NULL on ValueError/RecursionError */
    int producer = 0;
    if (request && request->type == JSON_OBJECT) {
        json_t *verb = json_obj_get(request, "verb");
        if (verb && verb->type == JSON_STRING && verb->str_val &&
            !strcmp(verb->str_val, "hosted-producer"))
            producer = 1;
    }
    json_free(request);
    return producer;
}

struct json_t *ctrldisp_is_producer(const char *raw) {
    return json_bool(ctrl_is_producer(raw) ? true : false);
}

/* dispatch() routes by verb: executor = self._by_verb.get(verb, self._controls)
 * (gateway/control_dispatch.py:33). _by_verb owns 'hosted-producer' and 'cron-fire'; every other verb, a non-string
 * verb, and any parse failure land on the controls pool. The crate used to model two pools; the cron-fire pool has its
 * own executor upstream so a burst of cron fires cannot hold identify/session-ticket work on. */
struct json_t *ctrldisp_select(const char *raw) {
    int kind = ctrl_verb_kind(raw);
    if (kind == 1) return json_string("producers");
    if (kind == 2) return json_string("cron-fire");
    return json_string("controls");
}
