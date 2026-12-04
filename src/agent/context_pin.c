/*
 * context_pin.c — C home for upstream Hermes agent/context_pin.py.
 * PoP: w6_contextpin_633375_is_context_pinned @ agent/context_pin.py:is_context_pinned
 * PoP: w6_contextpin_633375_context_pin_suffix @ agent/context_pin.py:context_pin_suffix
 * PoP: w6_contextpin_633375_context_window_marker @ agent/context_pin.py:context_window_marker
 * PoP: w6_contextpin_633375_context_window_suffix @ agent/context_pin.py:context_window_suffix
 */
#include "noc_w6_contextpin_633375.h"
#include <stdlib.h>
#include <string.h>

static int cp_pinned(int ck, const char *cv, int pk, const char *pv) {
    long long cfg, ctx;
    double cd;
    if (pk != W6_CP_INT) return 0;              /* isinstance(config, int) */
    cfg = strtoll(pv ? pv : "0", NULL, 10);
    if (cfg <= 0) return 0;                     /* config > 0 */
    if (ck == W6_CP_INT) {
        ctx = strtoll(cv ? cv : "0", NULL, 10);
        return ctx == cfg;
    }
    if (ck == W6_CP_BOOL) {                     /* True == 1, False == 0 in Python */
        ctx = (cv && !strcmp(cv, "true")) ? 1 : 0;
        return ctx == cfg;
    }
    if (ck == W6_CP_FLOAT) {
        cd = strtod(cv ? cv : "0", NULL);
        return cd == (double)cfg;
    }
    return 0;                                   /* str / None never equal an int */
}

int w6_contextpin_633375_is_context_pinned(int ck, const char *cv, int pk, const char *pv) {
    return cp_pinned(ck, cv, pk, pv) ? 1 : 0;
}

const char *w6_contextpin_633375_context_pin_suffix(int ck, const char *cv, int pk, const char *pv) {
    return cp_pinned(ck, cv, pk, pv) ? " (pinned)" : "";
}

/* is_fallback_context_length: an int, positive, and a non-empty model name, then the recorded-
 * defaults store decides. The store is the same one the resolver writes through
 * mm_recorded_resolution, so this agrees with every source the resolver consults instead of
 * re-deriving the answer from the number. */
extern int mm_was_context_defaulted(long ctx, const char *profile_home, const char *model,
                                    const char *base_url);

static int cp_fallback(int ck, const char *cv, const char *model, const char *base_url) {
    long long n;
    if (ck != W6_CP_INT) return 0;              /* type(x) is int (not bool, not float) */
    n = strtoll(cv ? cv : "0", NULL, 10);
    if (n <= 0) return 0;
    if (!model || !*model) return 0;
    return mm_was_context_defaulted((long)n, "", model, base_url ? base_url : "");
}

const char *w6_contextpin_633375_context_window_marker(int ck, const char *cv, int pk,
                                                       const char *pv, const char *model,
                                                       const char *base_url) {
    if (cp_pinned(ck, cv, pk, pv)) return "pinned";
    if (cp_fallback(ck, cv, model, base_url)) return "fallback";
    return "";
}

const char *w6_contextpin_633375_context_window_suffix(int ck, const char *cv, int pk,
                                                       const char *pv, const char *model,
                                                       const char *base_url) {
    const char *m = w6_contextpin_633375_context_window_marker(ck, cv, pk, pv, model, base_url);
    if (!strcmp(m, "pinned")) return " (pinned)";
    if (!strcmp(m, "fallback")) return " (fallback)";
    return "";
}

/* ---------------------------------------------------------------------------------------------
 * agent_context_marker
 *
 * Python:
 *   compressor = getattr(agent, "context_compressor", None)
 *   pin  = getattr(compressor, "_config_context_length", getattr(agent, "_config_context_length", None))
 *   route = {n: getattr(compressor, n, None) or getattr(agent, n, "") or "" for n in (model, provider, base_url)}
 *   window = getattr(compressor, "context_length", None)      # reading it RESOLVES the window
 *   own = getattr(compressor, "_context_default", None)
 *   if isinstance(own, tuple) and len(own)==3 and own[:2] == (compressor.model, compressor.base_url):
 *       pinned(window, pin) ? "pinned" : (type(own[2]) is int and own[2] == window) ? "fallback" : ""
 *   else:
 *       context_window_marker(window, pin, **route)
 *
 * Three details are easy to lose:
 *   - `or` is TRUTHINESS, not presence: an empty-string route component falls through to the agent.
 *   - own[:2] is compared against the compressor's RAW attributes (None when absent), NOT against the
 *     resolved route -- a compressor with no model attribute never matches its own tuple.
 *   - the tuple length must be exactly 3, so a 2- or 4-element cache is ignored entirely.
 * ------------------------------------------------------------------------------------------- */
static const char *cp_get_str(const char *v) { return v ? v : NULL; }

static const char *cp_route(const w6_cp_compressor *c, const w6_cp_agent *a, int which) {
    const char *cv = NULL, *av = NULL;
    if (c) cv = which == 0 ? c->model : which == 1 ? c->provider : c->base_url;
    if (a) av = which == 0 ? a->model : which == 1 ? a->provider : a->base_url;
    if (cv && *cv) return cv;              /* compressor.<name> or ... */
    if (av && *av) return av;              /* ... agent.<name> or "" */
    return "";
}

static int cp_own_matches(const w6_cp_compressor *c) {
    if (!c || !c->own_present) return 0;
    const char *cm = cp_get_str(c->model), *cb = cp_get_str(c->base_url);
    const char *om = cp_get_str(c->own_model), *ob = cp_get_str(c->own_base_url);
    if (!cm != !om) return 0;              /* one is None, the other is not */
    if (cm && strcmp(cm, om)) return 0;
    if (!cb != !ob) return 0;
    if (cb && strcmp(cb, ob)) return 0;
    return 1;
}

static int cp_window_equals(const char *own_w, int own_kind, const char *win, int win_kind) {
    /* type(own[2]) is int and own[2] == window -- Python's ==, so 128000.0 == 128000 matches. */
    if (own_kind != W6_CP_INT) return 0;
    long long a = strtoll(own_w ? own_w : "0", NULL, 10);
    if (win_kind == W6_CP_INT) return a == strtoll(win ? win : "0", NULL, 10);
    if (win_kind == W6_CP_FLOAT) return (double)a == strtod(win ? win : "0", NULL);
    if (win_kind == W6_CP_BOOL) return a == ((win && !strcmp(win, "true")) ? 1 : 0);
    return 0;                              /* str / None never equal an int */
}

const char *w6_contextpin_633375_agent_context_marker(const w6_cp_agent *agent) {
    const w6_cp_compressor *c = agent ? agent->compressor : NULL;
    int pin_kind;
    const char *pin;
    if (c && c->pin_kind != W6_CP_MISSING) { pin_kind = c->pin_kind; pin = c->pin; }
    else if (agent) { pin_kind = agent->pin_kind; pin = agent->pin; }
    else { pin_kind = W6_CP_NONE; pin = NULL; }

    int win_kind = (c && c->window_kind != W6_CP_MISSING) ? c->window_kind : W6_CP_NONE;
    const char *win = (c && c->window_kind != W6_CP_MISSING) ? c->window : NULL;

    if (cp_own_matches(c)) {
        if (cp_pinned(win_kind, win, pin_kind, pin)) return "pinned";
        if (cp_window_equals(c->own_window, c->own_window_kind, win, win_kind)) return "fallback";
        return "";
    }
    return w6_contextpin_633375_context_window_marker(win_kind, win, pin_kind, pin,
                                                      cp_route(c, agent, 0), cp_route(c, agent, 2));
}

/* _MARKER_SUFFIX = {"pinned": " (pinned)", "fallback": " (fallback)"} -- a .get() with "" as the
 * default, so an unrecognised marker loses the parenthesis instead of raising. */
const char *w6_contextpin_633375_agent_context_suffix(const w6_cp_agent *agent) {
    const char *m = w6_contextpin_633375_agent_context_marker(agent);
    if (!strcmp(m, "pinned")) return " (pinned)";
    if (!strcmp(m, "fallback")) return " (fallback)";
    return "";
}
