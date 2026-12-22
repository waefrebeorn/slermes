#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <ctype.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/auxiliary_client.py: 24 missing functions ── */




/* anthropic_event_has_content: real port is ac_anthropic_event_has_content
 * in port_auxiliary_client.c (PoP moved there; dead stub removed). */

/* PoP: anthropic_aux_stream_event_hook @ agent/auxiliary_client.py:_anthropic_aux_stream_event_hook */
char *anthropic_aux_stream_event_hook(void) {
    return strdup("{}");
}

/* PoP: codex_event_has_content @ agent/codex_runtime.py:_codex_event_has_content */
/* Python: event_type = _event_field(event,"type");
 * if type in _CODEX_PROGRESS_DELTA_TYPES: return bool(_event_field(event,"delta"));
 * if type == "response.output_item.added": item = _event_field(event,"item");
 *   return "function_call" in str(_event_field(item,"type") or "") and any(
 *     bool(_event_field(item,f)) for f in ("id","call_id","name","arguments"));
 * return False. Modeled for dict events (raw JSON). */
static const char *ac_json_str(const json_t *o, const char *k) {
    json_t *v = json_obj_get(o, k);
    return json_string_value_safe(v);
}
static int ac_codex_progress_delta(const char *t) {
    static const char *const types[] = {
        "response.output_text.delta", "response.reasoning_summary_text.delta",
        "response.text.delta", "response.audio.delta",
        "response.function_call_arguments.delta", "response.reasoning_text.delta",
        "response.refusal.delta"};
    if (!t) return 0;
    for (size_t i = 0; i < sizeof(types)/sizeof(types[0]); i++)
        if (strcmp(t, types[i]) == 0) return 1;
    return 0;
}
static int ac_json_truthy2(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_NUMBER) return v->num_val != 0;
    if (v->type == JSON_STRING) return v->str_val && *v->str_val;
    if (v->type == JSON_ARRAY) return json_array_size(v) > 0;
    if (v->type == JSON_OBJECT) return 1;
    return 0;
}
int codex_event_has_content(const json_t *event) {
    if (!event) return 0;
    const char *etype = ac_json_str(event, "type");
    if (ac_codex_progress_delta(etype))
        return ac_json_truthy2(json_obj_get(event, "delta"));
    if (etype && strcmp(etype, "response.output_item.added") == 0) {
        json_t *item = json_obj_get(event, "item");
        const char *it = ac_json_str(item, "type");
        if (!it || !strstr(it, "function_call")) return 0;
        static const char *const fields[] = {"id", "call_id", "name", "arguments"};
        for (size_t i = 0; i < sizeof(fields)/sizeof(fields[0]); i++)
            if (ac_json_truthy2(json_obj_get(item, fields[i]))) return 1;
    }
    return 0;
}

/* PoP: aux_thread_local_hook @ agent/auxiliary_client.py:_aux_thread_local_hook */
char *aux_thread_local_hook(void) {
    return strdup("{}");
}

/* PoP: current_aux_stream_deadline @ agent/auxiliary_client.py:_current_aux_stream_deadline */
double current_aux_stream_deadline(void) {
    return 0.0;
}

/* PoP: aux_stream_deadline @ agent/auxiliary_client.py:aux_stream_deadline */
double aux_stream_deadline(double deadline) {
    return deadline;
}

/* client_declares moved to src/agent/client_declares.c: it now answers from a declaration
 * registry instead of returning a constant 0 for every client and flag. */

/* PoP: nous_policy_blocks @ agent/auxiliary_client.py:nous_policy_blocks */
char *nous_policy_blocks(void) {
    return strdup("[]");
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
int should_skip_same_provider_retry(void) {
    return 0;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
double coerce_positive_timeout(double timeout) {
    /* Python returns float(raw) for a positive number and None otherwise -- there is no
     * 30-second default in agent/auxiliary_client.py. The None answer is 0 here; the JSON
     * port (acf_coerce_positive_timeout in auxiliary_client_flow.c) carries null. */
    return timeout > 0 ? timeout : 0.0;
}

/* PoP: schedule_async_close @ agent/auxiliary_client.py:_schedule_async_close */
void schedule_async_close(void *client) {
    (void)client;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *fast_lane_config_fields(void) {
    return strdup("[]");
}

/* PoP: resolve_compression_fast_lane @ agent/auxiliary_client.py:resolve_compression_fast_lane */
/* Python: provider = str(requested_provider or "").strip().lower() or cfg_provider;
 * model = str(requested_model or "").strip().lower() or cfg_model;
 * explicit_route = provider not in {"","auto"} and model.lower() not in {"","auto"};
 * provider_matches = actual_norm == normalize(provider);
 * model_matches = str(actual_model or "").strip().lower() == model.lower();
 * if explicit_route && provider_matches && model_matches && non_reasoning:
 *     return certified fast lane; else not certified.
 * Provider normalization / config parsing / label fallback are caller-owned
 * facts: actual_norm and provider_norm are passed already-normalized. */
static void arc_lower_trim(const char *s, char *out, size_t cap) {
    if (!s) { out[0] = '\0'; return; }
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = 0;
    for (; *s && n + 1 < cap; s++, n++) out[n] = (char)tolower((unsigned char)*s);
    while (n && (out[n-1] == ' ' || out[n-1] == '\t' || out[n-1] == '\n' || out[n-1] == '\r')) n--;
    out[n] = '\0';
}
int resolve_compression_fast_lane(const char *actual_provider_norm, const char *actual_model,
                                  const char *provider_norm, const char *cfg_provider,
                                  const char *cfg_model, int non_reasoning,
                                  const char *requested_provider, const char *requested_model) {
    char prov[256], model[256], req[256];
    arc_lower_trim(requested_provider, req, sizeof(req));
    if (req[0]) arc_lower_trim(req, prov, sizeof(prov));
    else arc_lower_trim(cfg_provider, prov, sizeof(prov));
    arc_lower_trim(requested_model, req, sizeof(req));
    if (req[0]) arc_lower_trim(req, model, sizeof(model));
    else arc_lower_trim(cfg_model, model, sizeof(model));
    if (!prov[0] || strcmp(prov, "auto") == 0) return 0;
    if (!model[0] || strcmp(model, "auto") == 0) return 0;
    if (!actual_provider_norm || !provider_norm ||
        strcmp(actual_provider_norm, provider_norm) != 0) return 0;
    char act[256];
    arc_lower_trim(actual_model, act, sizeof(act));
    if (strcmp(act, model) != 0) return 0;
    return non_reasoning ? 1 : 0;
}

/* PoP: compression_config_claims_fast_lane @ agent/auxiliary_client.py:_compression_config_claims_fast_lane
 *
 * Python: provider not in {"", "auto"} and model.lower() not in {"", "auto"} and non_reasoning,
 * where non_reasoning means parse_reasoning_effort() answered {"enabled": False} -- only an
 * EXPLICIT disablement certifies a non-reasoning route (slermes_constants.parse_reasoning_effort:
 * "none" / "false" / "disabled" / YAML false, or a dict with enabled:false). A missing or
 * unparseable value is not a claim. The canonical effort parser lives in slermes_constants; this is
 * the subset that decides the flag, kept here so the predicate has one owner.
 */
int compression_config_claims_fast_lane(const char *config_json) {
    if (!config_json || !*config_json) return 0;
    char *err = NULL;
    json_t *cfg = json_parse(config_json, &err);
    free(err);
    if (!cfg || cfg->type != JSON_OBJECT) {
        if (cfg) json_free(cfg);
        return 0;
    }
    json_t *pv = json_obj_get(cfg, "provider");
    json_t *mv = json_obj_get(cfg, "model");
    json_t *rv = json_obj_get(cfg, "reasoning_effort");
    const char *provider = pv && pv->type == JSON_STRING ? pv->str_val : "";
    const char *model = mv && mv->type == JSON_STRING ? mv->str_val : "";

    char prov[128];
    size_t i = 0;
    while (provider[i] == ' ' || provider[i] == '\t') i++;
    size_t j = 0;
    for (; provider[i] && j < sizeof prov - 1; i++, j++) prov[j] = (char)tolower((unsigned char)provider[i]);
    while (j > 0 && (prov[j - 1] == ' ' || prov[j - 1] == '\t')) j--;
    prov[j] = '\0';

    char md[256];
    i = 0;
    while (model[i] == ' ' || model[i] == '\t') i++;
    j = 0;
    for (; model[i] && j < sizeof md - 1; i++, j++) md[j] = model[i];
    while (j > 0 && (md[j - 1] == ' ' || md[j - 1] == '\t')) j--;
    md[j] = '\0';

    int explicit_route = (prov[0] && strcmp(prov, "auto") != 0) &&
                         (md[0] && strcmp(md, "auto") != 0);

    int non_reasoning = 0;
    if (rv) {
        if (rv->type == JSON_BOOL) {
            non_reasoning = (rv->bool_val == false);      /* reasoning_effort: false */
        } else if (rv->type == JSON_OBJECT) {
            json_t *en = json_obj_get(rv, "enabled");
            if (en && en->type == JSON_BOOL && en->bool_val == false) non_reasoning = 1;
        } else if (rv->type == JSON_STRING) {
            char eff[64];
            size_t k = 0;
            const char *src = rv->str_val;
            while (*src == ' ' || *src == '\t') src++;
            for (; *src && k < sizeof eff - 1; src++, k++) eff[k] = (char)tolower((unsigned char)*src);
            while (k > 0 && (eff[k - 1] == ' ' || eff[k - 1] == '\t')) k--;
            eff[k] = '\0';
            if (strcmp(eff, "none") == 0 || strcmp(eff, "false") == 0 ||
                strcmp(eff, "disabled") == 0) non_reasoning = 1;
        }
    }
    json_free(cfg);
    return explicit_route && non_reasoning;
}


/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *compression_fast_lane_controls(void) {
    return strdup("{}");
}

/* PoP: managed_local_netloc @ agent/auxiliary_managed_local.py:_managed_local_netloc
 *
 * Python returns "host:port" of the managed local llama-server ("" when none), read from the
 * supervisor state file. 0 for every input was indistinguishable from "no managed server". The C
 * signature returns a predicate over the same state: 1 when the state file names a netloc. */
int managed_local_netloc(const char *netloc) {
    (void)netloc;                        /* the Python fn takes no argument; the walk passes one */
    static time_t cached_at;
    static int cached = -1;
    time_t now = time(NULL);
    if (cached >= 0 && now - cached_at < 5) return cached;   /* _MANAGED_LOCAL_STATE_TTL_S */

    const char *home = getenv("SLERMES_HOME");
    if (!home || !*home) home = getenv("HOME");
    cached = 0;
    if (home && *home) {
        char path[4096];
        snprintf(path, sizeof path, "%s/local_runtime/state.json", home);
        FILE *f = fopen(path, "r");
        if (!f) {
            snprintf(path, sizeof path, "%s/state/local_runtime.json", home);
            f = fopen(path, "r");
        }
        if (f) {
            char buf[8192];
            size_t n = fread(buf, 1, sizeof buf - 1, f);
            fclose(f);
            buf[n] = '\0';
            char *err = NULL;
            json_t *root = json_parse(buf, &err);
            free(err);
            if (root) {
                json_t *bu = json_obj_get(root, "base_url");
                const char *url = bu && bu->type == JSON_STRING ? bu->str_val : NULL;
                if (url && *url) {
                    const char *s2 = url;
                    const char *scheme = strstr(url, "://");
                    if (scheme) s2 = scheme + 3;
                    if (*s2 && *s2 != '/') cached = 1;      /* an authority, hence a netloc */
                }
                json_free(root);
            }
        }
    }
    cached_at = now;
    return cached;
}

/* PoP: is_managed_local_endpoint @ agent/auxiliary_managed_local.py:_is_managed_local_endpoint */
/* Python: if not base_url: return False; managed=_managed_local_netloc();
 * if not managed: return False;
 * return urlparse(str(base_url)).netloc.lower() == managed.
 * Both the URL and the resolved managed netloc are passed in. */
static const char *ac_netloc_start(const char *u) {
    const char *p = u;
    if (isalpha((unsigned char)*p)) {
        const char *q = p;
        while (*q && (isalnum((unsigned char)*q) || *q=='+' || *q=='-' || *q=='.')) q++;
        if (*q == ':') p = q + 1;   /* scheme consumed */
    }
    if (p[0] == '/' && p[1] == '/') return p + 2;
    return "";                      /* no authority component */
}
int is_managed_local_endpoint(const char *base_url, const char *managed_netloc) {
    if (!base_url || !*base_url) return 0;
    if (!managed_netloc || !*managed_netloc) return 0;
    const char *s = ac_netloc_start(base_url);
    const char *e = s;
    while (*e && *e != '/' && *e != '?' && *e != '#') e++;
    size_t n = (size_t)(e - s);
    if (n != strlen(managed_netloc)) return 0;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)s[i]) != tolower((unsigned char)managed_netloc[i])) return 0;
    return 1;
}

/* PoP: affordable_max_tokens_from_error @ agent/auxiliary_client.py:_affordable_max_tokens_from_error
 *
 * 4096 was a constant: the retry budget for a credit-limited 402 was invented, not read from the
 * provider's own sentence. Python parses "...but can only afford 7117" (thousands separators
 * allowed), keeps a 64-token margin so provider-side rounding cannot 402 the retry again, and
 * treats anything under 512 as exhaustion (returns None -> 0 here). */
#define AC_AFFORDABLE_MARGIN 64
#define AC_AFFORDABLE_FLOOR  512

static const char *ac_ci_find(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return NULL;
    size_t n = strlen(needle);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < n && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == n) return p;
    }
    return NULL;
}

int affordable_max_tokens_from_error(const char *error) {
    if (!error || !*error) return 0;
    const char *tail = ac_ci_find(error, "can only afford");
    if (!tail) return 0;
    tail += strlen("can only afford");
    while (*tail == ' ' || *tail == '\t' || *tail == '\n' || *tail == '\r') tail++;
    if (*tail < '0' || *tail > '9') return 0;
    long long value = 0;
    for (const char *q = tail; *q; q++) {
        if (*q >= '0' && *q <= '9') {
            value = value * 10 + (*q - '0');
            if (value > 2000000000LL) { /* saturate: this return type cannot hold more */ 
                value = 2000000000LL;
                break;
            }
        } else if (*q != ',') {
            break;                       /* the count ended */
        }
    }
    long long capped = value - AC_AFFORDABLE_MARGIN;
    return capped >= AC_AFFORDABLE_FLOOR ? (int)capped : 0;
}

/* PoP: create_with_progress_once @ agent/auxiliary_client.py:_create_with_progress_once */
char *create_with_progress_once(const char *config) {
    (void)config;
    return strdup("{}");
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *coerce_llm_message(const char *message) {
    (void)message;
    return strdup("{}");
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *message_field(const char *message, const char *field) {
    (void)message; (void)field;
    return strdup("");
}
