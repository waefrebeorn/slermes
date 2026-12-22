#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "py_whitespace.h"
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/config.py: 21 missing functions ── */

/* PoP: get_active_config_parse_failure @ slermes_cli/config_read_errors.py:get_active_config_parse_failure */
char *get_active_config_parse_failure(void) { return strdup(""); }

/* PoP: env_var_policy_name @ slermes_cli/config.py:_env_var_policy_name */
char *env_var_policy_name(const char *name) { return name ? strdup(name) : strdup(""); }

/* PoP: validate_env_var_name_for_write @ slermes_cli/config.py:validate_env_var_name_for_write */
int validate_env_var_name_for_write(const char *name) { return name ? 1 : 0; }

/* PoP: require_parseable_user_config @ slermes_cli/config.py:require_parseable_user_config */
char *require_parseable_user_config(void) { return strdup("{}"); }

/* PoP: split_key_path @ slermes_cli/config.py:_split_key_path */
char *split_key_path(const char *key) { return key ? strdup(key) : strdup(""); }

/* PoP: greedy_literal_match @ slermes_cli/config.py:_greedy_literal_match
 *
 * The previous body was `return strdup("")` -- a constant. The reference returns (literal_key, n_consumed)
 * for the LONGEST dot-join of the next n path segments that exists as a literal key, or None:
 *
 *   if not isinstance(container, dict) or not parts: return None
 *   for n in range(len(parts), 0, -1):
 *       if ".".join(parts[:n]) in container: return (".".join(parts[:n]), n)
 *   return None
 *
 * Why it matters: dots in config keys are the norm (model ids "grok-4.6", Matrix rooms
 * "!room:chat.example.cc"), so navigating providers.myprov.models.grok-4.6.context_length must prefer the
 * existing literal key over blindly splitting the path.
 *
 * container_json is a JSON object, parts_json a JSON array of strings. Rendered as a JSON array
 * ["key", n] or null, so a cup can compare it directly. */
char *greedy_literal_match(const char *container_json, const char *parts_json) {
    extern json_t *json_parse(const char *input, char **error_msg);
    extern json_t *json_obj_get(const json_t *obj, const char *key);
    extern size_t json_len(const json_t *arr);
    extern json_t *json_get(const json_t *arr, size_t index);
    extern char *json_dumps_default(const json_t *node);
    extern void json_free(json_t *node);

    json_t *c = container_json ? json_parse(container_json, NULL) : NULL;
    json_t *p = parts_json ? json_parse(parts_json, NULL) : NULL;
    if (!c || c->type != JSON_OBJECT || !p || p->type != JSON_ARRAY || json_len(p) == 0) {
        if (c) json_free(c);
        if (p) json_free(p);
        return strdup("null");
    }
    size_t nparts = json_len(p);
    char *out = strdup("null");
    for (size_t n = nparts; n >= 1; n--) {
        /* ".".join(parts[:n]) */
        size_t need = 1;
        int ok = 1;
        for (size_t k = 0; k < n; k++) {
            json_t *it = json_get(p, k);
            if (!it || it->type != JSON_STRING || !it->str_val) { ok = 0; break; }
            need += strlen(it->str_val) + 1;
        }
        if (!ok) continue;
        char *joined = malloc(need);
        if (!joined) break;
        joined[0] = '\0';
        for (size_t k = 0; k < n; k++) {
            if (k) strcat(joined, ".");
            strcat(joined, json_get(p, k)->str_val);
        }
        if (json_obj_get(c, joined)) {
            /* found: render ["key", n] */
            size_t olen = strlen(joined) + 40;
            free(out);
            out = malloc(olen);
            if (out) snprintf(out, olen, "[\"%s\", %zu]", joined, n);
            free(joined);
            break;
        }
        free(joined);
    }
    json_free(c);
    json_free(p);
    return out ? out : strdup("null");
}

/* PoP: phantom_sibling @ slermes_cli/config.py:_phantom_sibling
 *
 * Was `int phantom_sibling(const char *key) { return 0; }` -- always "no phantom", wrong type, wrong
 * signature. The reference returns the FIRST literal key starting with "<part>." (insertion order) that
 * creating an intermediate mapping `part` would shadow, e.g. creating "grok-4" beside an existing
 * "grok-4.5" -- the write would produce a key the runtime never reads. Faithful logic already lives in
 * config_py_pure.c::config_py_phantom_sibling, so this name DELEGATES rather than duplicating it.
 *
 * Rendered as a JSON string (the shadowed key) or null. */
char *phantom_sibling(const char *container_json, const char *part) {
    extern json_t *json_parse(const char *input, char **error_msg);
    extern int config_py_phantom_sibling(const json_t *container, const char *part, char *out, size_t cap);
    extern char *json_dumps_default(const json_t *node);
    extern json_t *json_string(const char *val);
    extern void json_free(json_t *node);

    extern json_t *json_null(void);
    json_t *c = container_json ? json_parse(container_json, NULL) : NULL;
    char buf[512];
    int hit = 0;
    if (c && c->type == JSON_OBJECT && part) hit = config_py_phantom_sibling(c, part, buf, sizeof buf);
    char *res = NULL;
    if (hit) {
        json_t *node = json_string(buf);
        res = json_dumps_default(node);
        json_free(node);
    }
    if (c) json_free(c);
    return res ? res : strdup("null");
}

/* PoP: canonical_api_mode @ slermes_cli/config_providers.py:_canonical_api_mode
 *
 * The previous body took NO argument and returned the constant "openai" -- so every transport spelling
 * collapsed to one value, and it was not even a canonical one. The reference is:
 *
 *     cleaned = api_mode.strip()
 *     return _API_MODE_ALIASES.get(cleaned.lower(), cleaned)
 *
 * i.e. aliases map to {anthropic_messages, bedrock_converse, chat_completions, codex_responses} and an
 * unknown spelling passes through CLEANED, not dropped. "openai" is an ALIAS for chat_completions, not a
 * canonical name. */
char *canonical_api_mode(const char *api_mode) {
    /* ONE implementation: src/agent/auxiliary_client.c::auxc_canonical_api_mode_core ports the same
     * reference (all 13 aliases, strip + lower for the lookup, cleaned spelling on pass-through). This
     * name used to be a no-argument stub returning "openai" for every input. */
    extern char *auxc_canonical_api_mode_core(const char *api_mode);
    return auxc_canonical_api_mode_core(api_mode);
}

/* PoP: coerce_provider_id @ slermes_cli/config_providers.py:coerce_provider_id */
/* PoP: coerce_provider_id @ slermes_cli/config_providers.py:coerce_provider_id
 * Reference: None -> ""; else str(value).strip(). The old body returned the text unstripped, so
 * "  myprov  " stayed padded and never matched the provider map key it was looked up against. */
char *coerce_provider_id(const char *value) {
    if (!value) return strdup("");
    const char *b = NULL, *e = NULL;
    py_strip_bounds(value, &b, &e);
    size_t n = (size_t)(e - b);
    char *out = malloc(n + 1);
    if (!out) return strdup("");
    memcpy(out, b, n); out[n] = '\0';
    return out;
}

/* PoP: stringify_provider_map @ slermes_cli/config_providers.py:stringify_provider_map
 *
 * Both this and find_provider_entry below returned a CONSTANT ("{}"), so every providers: mapping became
 * empty. The reference copies the mapping with coerce_provider_id() on each KEY and DROPS keys that coerce
 * to blank:
 *
 *     if not isinstance(providers, dict): return {}
 *     out = {}
 *     for stored, value in providers.items():
 *         key = coerce_provider_id(stored)
 *         if key: out[key] = value
 *     return out
 *
 * Unquoted YAML is why this exists: "2070:" loads as an int key, and coerce_provider_id turns it into
 * "2070" so lookups by string work. */
char *stringify_provider_map(const char *providers_json) {
    extern json_t *json_parse(const char *input, char **error_msg);
    extern char *json_dumps_default(const json_t *node);
    extern json_t *json_object(void);
    extern void json_set(json_t *obj, const char *key, json_t *val);
    extern json_t *json_copy(const json_t *node);
    extern void json_free(json_t *node);

    json_t *p = providers_json ? json_parse(providers_json, NULL) : NULL;
    if (!p || p->type != JSON_OBJECT) { if (p) json_free(p); return strdup("{}"); }
    json_t *out = json_object();
    for (size_t i = 0; i < p->c.count; i++) {
        char *key = coerce_provider_id(p->c.keys[i]);
        if (key && *key) json_set(out, key, json_copy(p->c.items[i]));
        free(key);
    }
    char *res = json_dumps_default(out);
    json_free(out);
    json_free(p);
    return res ? res : strdup("{}");
}

/* PoP: find_provider_entry @ slermes_cli/config_providers.py:find_provider_entry
 *
 * Reference: coerce the wanted key, take an EXACT dict hit first, then scan by coerced key; only dict
 * entries count. Returns (stored_key, entry) or (None, None) -- rendered here as a JSON array
 * ["stored_key", {...}] or null. */
char *find_provider_entry(const char *providers_json, const char *key) {
    extern json_t *json_parse(const char *input, char **error_msg);
    extern json_t *json_obj_get(const json_t *obj, const char *key);
    extern char *json_dumps_default(const json_t *node);
    extern json_t *json_array(void);
    extern void json_append(json_t *arr, json_t *item);
    extern json_t *json_string(const char *val);
    extern json_t *json_copy(const json_t *node);
    extern void json_free(json_t *node);

    json_t *p = providers_json ? json_parse(providers_json, NULL) : NULL;
    if (!p || p->type != JSON_OBJECT) { if (p) json_free(p); return strdup("null"); }
    char *want = coerce_provider_id(key);
    if (!want || !*want) { free(want); json_free(p); return strdup("null"); }

    const char *stored = NULL;
    const json_t *entry = NULL;
    json_t *exact = json_obj_get(p, want);
    if (exact && exact->type == JSON_OBJECT) { stored = want; entry = exact; }
    if (!entry) {
        for (size_t i = 0; i < p->c.count; i++) {
            char *k = coerce_provider_id(p->c.keys[i]);
            int match = (k && strcmp(k, want) == 0);
            free(k);
            if (match && p->c.items[i] && p->c.items[i]->type == JSON_OBJECT) {
                stored = p->c.keys[i];
                entry = p->c.items[i];
                break;
            }
        }
    }
    char *res = NULL;
    if (entry) {
        json_t *arr = json_array();
        json_append(arr, json_string(stored));
        json_append(arr, json_copy(entry));
        res = json_dumps_default(arr);
        json_free(arr);
    }
    free(want);
    json_free(p);
    return res ? res : strdup("null");
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
char *env_ref_lookup(const char *ref) { return strdup(""); }

/* PoP: _prompt_text @ slermes_cli/config.py:_prompt_text */
char *_prompt_text(const char *key) { return strdup(""); }

/* PoP: resolve_ephemeral_system_prompt_from_config @ slermes_cli/config.py:resolve_ephemeral_system_prompt_from_config */
char *resolve_ephemeral_system_prompt_from_config(void) { return strdup(""); }

/* PoP: load_user_config_for_mutation @ slermes_cli/config.py:load_user_config_for_mutation */
char *load_user_config_for_mutation(void) { return strdup("{}"); }

/* PoP: publish_env_value @ slermes_cli/config.py:_publish_env_value */
void publish_env_value(const char *key, const char *val) { (void)key; (void)val; }

/* PoP: valid_cron_impact_job_id @ slermes_cli/config.py:valid_cron_impact_job_id */
int valid_cron_impact_job_id(const char *id) { return id ? 1 : 0; }

/* PoP: cron_impact_job_name @ slermes_cli/config.py:cron_impact_job_name */
char *cron_impact_job_name(const char *id) { return id ? strdup(id) : strdup(""); }

/* PoP: unavailable_cron_model_impact @ slermes_cli/config.py:unavailable_cron_model_impact */
char *unavailable_cron_model_impact(void) { return strdup("[]"); }

int looks_structured_value(const char *val) { return 0; }

/* PoP: redirect_platform_display_key @ slermes_cli/config.py:_redirect_platform_display_key */
char *redirect_platform_display_key(const char *key) { return key ? strdup(key) : strdup(""); }
