#ifndef NOC_W6_CONTEXTPIN_633375_H
#define NOC_W6_CONTEXTPIN_633375_H

struct json_t;

/* PoP: w6_contextpin_633375_agent_context_marker @ agent/context_pin.py:agent_context_marker
 *
 * The reference reads an agent and its compressor with getattr(), so "attribute present" and
 * "attribute set to None" are different answers. W6_CP_MISSING says the attribute does not exist
 * (the getattr default applies); a W6_CP_NONE kind says it exists and is None. */
#define W6_CP_MISSING (-1)

typedef struct {
    int pin_kind;               /* compressor._config_context_length; W6_CP_MISSING == absent */
    const char *pin;
    int window_kind;            /* compressor.context_length; W6_CP_MISSING == absent */
    const char *window;
    const char *model;          /* raw attributes, NULL == absent (compared against own[]) */
    const char *provider;
    const char *base_url;
    int own_present;            /* compressor._context_default exists */
    const char *own_model;      /* own[0], NULL == None */
    const char *own_base_url;   /* own[1], NULL == None */
    int own_window_kind;        /* type(own[2]); W6_CP_MISSING == None */
    const char *own_window;
} w6_cp_compressor;

typedef struct {
    const w6_cp_compressor *compressor;   /* NULL == no context_compressor */
    int pin_kind;               /* agent._config_context_length */
    const char *pin;
    const char *model;
    const char *provider;
    const char *base_url;
} w6_cp_agent;

const char *w6_contextpin_633375_agent_context_marker(const w6_cp_agent *agent);

/* PoP: w6_contextpin_633375_agent_context_suffix @ agent/context_pin.py:agent_context_suffix
 * _MARKER_SUFFIX.get(marker, ""): an unknown marker (including "") yields "", never an error. */
const char *w6_contextpin_633375_agent_context_suffix(const w6_cp_agent *agent);

/* PoP: w6_contextpin_633375_advertised_context_length @ agent/context_pin.py:advertised_context_length
 * Provider-advertised window from LOCAL sources only, in the reference's order: the persistent
 * cache for this endpoint, then the models.dev disk cache, then the hardcoded catalogue.
 * Returns -1 for None (no local source knows this model). */
long w6_contextpin_633375_advertised_context_length(const char *model, const char *base_url);

/* PoP: w6_contextpin_633375_warn_once_on_pin_disagreement @ agent/context_pin.py:warn_once_on_pin_disagreement
 * Returns 1 when the warning FIRED (the pin still wins), 0 otherwise. The pin is passed as a typed
 * value because the reference's first guard is is_context_pinned(pin, pin) -- a TYPE and
 * positivity test, not an equality one, so a bool or float pin must be rejected. */
int w6_contextpin_633375_warn_once_on_pin_disagreement(const char *model, const char *base_url,
                                                       int pin_kind, const char *pin);
void w6_contextpin_633375_warned_pins_clear(void);
size_t w6_contextpin_633375_warned_pins_size(void);

#ifdef __cplusplus
extern "C" {
#endif

/* Python-ish scalar kinds used by the port to mirror isinstance() checks.
 * W6_CP_INT=0 (decimal string), W6_CP_BOOL=1 ("true"/"false"),
 * W6_CP_FLOAT=2 (decimal), W6_CP_NONE=3 (ignored), W6_CP_STR=4 (literal). */
enum {
    W6_CP_INT = 0,
    W6_CP_BOOL = 1,
    W6_CP_FLOAT = 2,
    W6_CP_NONE = 3,
    W6_CP_STR = 4
};

/* PoP: w6_contextpin_633375_is_context_pinned @ agent/context_pin.py:is_context_pinned
 * True when the shown window equals a positive int model.context_length pin. */
int w6_contextpin_633375_is_context_pinned(int context_kind, const char *context_value,
                                           int config_kind, const char *config_value);

/* PoP: w6_contextpin_633375_context_pin_suffix @ agent/context_pin.py:context_pin_suffix */
const char *w6_contextpin_633375_context_pin_suffix(int context_kind, const char *context_value,
                                                    int config_kind, const char *config_value);

/* PoP: w6_contextpin_633375_context_window_marker @ agent/context_pin.py:context_window_marker
 * The fallback branch reads the recorded-defaults store (mm_was_context_defaulted), so base_url
 * is part of the question -- the reference keys records by (model, base_url). */
const char *w6_contextpin_633375_context_window_marker(int context_kind, const char *context_value,
                                                       int config_kind, const char *config_value,
                                                       const char *model, const char *base_url);

/* PoP: w6_contextpin_633375_context_window_suffix @ agent/context_pin.py:context_window_suffix */
const char *w6_contextpin_633375_context_window_suffix(int context_kind, const char *context_value,
                                                       int config_kind, const char *config_value,
                                                       const char *model, const char *base_url);

#ifdef __cplusplus
}
#endif
#endif /* NOC_W6_CONTEXTPIN_633375_H */
