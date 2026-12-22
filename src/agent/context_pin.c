/*
 * context_pin.c — C home for upstream Slermes agent/context_pin.py.
 * PoP: w6_contextpin_633375_is_context_pinned @ agent/context_pin.py:is_context_pinned
 * PoP: w6_contextpin_633375_context_pin_suffix @ agent/context_pin.py:context_pin_suffix
 * PoP: w6_contextpin_633375_context_window_marker @ agent/context_pin.py:context_window_marker
 * PoP: w6_contextpin_633375_context_window_suffix @ agent/context_pin.py:context_window_suffix
 */
#include "noc_w6_contextpin_633375.h"
#include "slermes_py_helpers.h"
#include "slermes_json.h"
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

/* ---------------------------------------------------------------------------------------------
 * advertised_context_length
 *
 * Python order, and the order is the contract:
 *   model = _strip_provider_prefix(str(model or "")); if not model: None
 *   if base_url: cached = get_cached_context_length(model, base_url); if cached: return int(cached)
 *   entry = _load_model_metadata_disk_cache().get(model) or {}
 *   ctx = entry.get("context_length") if isinstance(entry, dict) else None
 *   if isinstance(ctx, int) and ctx > 0: return ctx
 *   hit = _longest_key_match(DEFAULT_CONTEXT_LENGTHS, model.lower())
 *   return hit[1] if hit else None
 *
 * LOCAL SOURCES ONLY, deliberately: users pin precisely when the endpoint cannot report its
 * window, so this must not add a network probe or startup latency to the check.
 * ------------------------------------------------------------------------------------------- */
extern const char *mm_strip_provider_prefix(const char *model);
extern json_t *mm_load_model_metadata_disk_cache(void);
extern json_t *mm_default_context_lengths(void);
extern json_t *mm_longest_key_match(const json_t *table, const char *model_lower,
                                    char *key_out, size_t key_cap);
extern int get_cached_context_length(const char *model, const char *base_url);

static char *cp_lower_dup(const char *s) {
    size_t n = s ? strlen(s) : 0;
    char *out = malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        out[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
    }
    out[n] = '\0';
    return out;
}

long w6_contextpin_633375_advertised_context_length(const char *model_in, const char *base_url) {
    const char *stripped = mm_strip_provider_prefix(model_in ? model_in : "");
    if (!stripped || !*stripped) return -1;
    char *model = strdup(stripped);
    if (!model) return -1;

    if (base_url && *base_url) {
        int cached = get_cached_context_length(model, base_url);
        /* Python: `if cached:` -- 0 is falsy and -1 is the C "absent" sentinel. */
        if (cached != -1 && cached != 0) { free(model); return (long)cached; }
    }

    long out = -1;
    json_t *doc = mm_load_model_metadata_disk_cache();
    json_t *entry = doc ? json_obj_get(doc, model) : NULL;
    if (entry && entry->type == JSON_OBJECT) {
        json_t *ctx = json_obj_get(entry, "context_length");
        if (ctx && ctx->type == JSON_NUMBER) {
            long v = (long)ctx->num_val;
            if (v > 0) out = v;                 /* isinstance(int) and > 0 */
        }
    }
    if (doc) json_free(doc);

    if (out < 0) {
        char *lower = cp_lower_dup(model);
        if (lower) {
            json_t *table = mm_default_context_lengths();
            json_t *hit = table ? mm_longest_key_match(table, lower, NULL, 0) : NULL;
            if (hit && hit->type == JSON_NUMBER) out = (long)hit->num_val;
            if (table) json_free(table);
            free(lower);
        }
    }
    free(model);
    return out;
}

/* ---------------------------------------------------------------------------------------------
 * warn_once_on_pin_disagreement
 *
 * Python:
 *   if not is_context_pinned(pin, pin): return False      # TYPE + positivity, not equality
 *   advertised = advertised_context_length(model, base_url)
 *   if not advertised or advertised == pin: return False
 *   key = (str(model), int(pin)); if key in _warned_pins: return False
 *   _warned_pins.add(key); logger.warning(...); return True
 *
 * The pin still WINS: this only tells the user their pin disagrees with what the provider
 * advertises. is_context_pinned(pin, pin) is the subtle guard -- it rejects bools and floats,
 * which `if not pin` would accept.
 * ------------------------------------------------------------------------------------------- */
static json_t *g_warned_pins = NULL;

void w6_contextpin_633375_warned_pins_clear(void) {
    if (g_warned_pins) { json_free(g_warned_pins); g_warned_pins = NULL; }
}
size_t w6_contextpin_633375_warned_pins_size(void) {
    return g_warned_pins ? g_warned_pins->c.count : 0;
}

int w6_contextpin_633375_warn_once_on_pin_disagreement(const char *model, const char *base_url,
                                                       int pin_kind, const char *pin) {
    if (!cp_pinned(pin_kind, pin, pin_kind, pin)) return 0;

    long advertised = w6_contextpin_633375_advertised_context_length(model, base_url);
    if (advertised <= 0) return 0;                       /* not advertised */
    long cfg = strtoll(pin ? pin : "0", NULL, 10);
    if (advertised == cfg) return 0;                     /* they agree */

    char key[512];
    snprintf(key, sizeof key, "%s\x01%ld", model ? model : "", cfg);
    if (!g_warned_pins) g_warned_pins = json_object();
    if (json_obj_get(g_warned_pins, key)) return 0;
    json_set(g_warned_pins, key, json_bool(true));
    return 1;
}