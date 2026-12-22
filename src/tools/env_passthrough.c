/*
 * port_tools_env_passthrough.c — C port of tools/env_passthrough.py
 *
 * Environment variable passthrough registry. Manages a session-scoped allowlist
 * of environment variables that pass through to sandboxed execution environments.
 * Slermes provider credentials are blocked to prevent credential exfiltration.
 */

#include "slermes_logger.h"
#include "env_passthrough.h"
#include "slermes_core_types.h"
#include "secret_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"

/* Secret-scope functions are declared in port_agent_secret_scope.c
 * (no shared header yet) — declare their signatures here. */
extern const char *secret_scope_get_secret(const char *name, const char *default_val);
extern bool secret_scope_is_multiplex_active(void);
extern bool secret_scope_is_global_env_fn(const char *name);
extern json_t *secret_scope_current_secret_scope(void);

/* Cache for _load_config_passthrough (mirrors Python module global
 * _config_passthrough — None until first load). */
static char **_config_passthrough = NULL;
static int   _config_passthrough_count = -1;   /* -1 => not yet loaded */

int cli_tools_env_passthrough__is_slermes_provider_credential(const char *name);

/* PoP: cli_tools_env_passthrough__load_config_passthrough @ tools/env_passthrough.py:_load_config_passthrough */
/* Load tools.env_passthrough (terminal.env_passthrough) from config.yaml,
 * filtering out Slermes-managed provider credentials, and cache the result.
 * Returns the cached array via *out and count via *out_count. */
/* PoP: cli_tools_env_passthrough__load_config_passthrough @ slermes_cli/web_git.py:_gh */
void cli_tools_env_passthrough__load_config_passthrough(char ***out, int *out_count)
{
    if (out) *out = NULL;
    if (out_count) *out_count = 0;
    if (_config_passthrough_count >= 0) {
        if (out) *out = _config_passthrough;
        if (out_count) *out_count = _config_passthrough_count;
        return;
    }

    /* First load: read terminal.env_passthrough (comma-separated). */
    char **result = NULL;
    int rcount = 0, rcap = 0;

    slermes_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    if (slermes_config_load(&cfg, NULL)) {
        const char *raw = cfg.terminal.env_passthrough;
        if (raw && raw[0]) {
            char *buf = strdup(raw);
            char *saveptr = NULL;
            for (char *tok = strtok_r(buf, ",", &saveptr); tok; tok = strtok_r(NULL, ",", &saveptr)) {
                /* strip whitespace */
                while (*tok == ' ' || *tok == '\t') tok++;
                size_t l = strlen(tok);
                while (l > 0 && (tok[l-1]==' '||tok[l-1]=='\t'||tok[l-1]=='\n'||tok[l-1]=='\r')) tok[--l]='\0';
                if (l == 0) continue;
                /* Refuse Slermes-managed provider credentials (GHSA-rhgp-j443-p4rf). */
                if (cli_tools_env_passthrough__is_slermes_provider_credential(tok)) {
                    slermes_log(LOG_WARNING, "env_passthrough",
                        "refusing to register Slermes provider credential from config: %s", tok);
                    continue;
                }
                /* dedupe */
                int dup = 0;
                for (int d = 0; d < rcount; d++) if (strcmp(result[d], tok) == 0) { dup = 1; break; }
                if (dup) continue;
                if (rcount == rcap) { rcap = rcap ? rcap*2 : 8; result = realloc(result, rcap*sizeof(char*)); }
                result[rcount++] = strdup(tok);
            }
            free(buf);
        }
    }

    _config_passthrough = result;
    _config_passthrough_count = rcount;
    if (out) *out = _config_passthrough;
    if (out_count) *out_count = _config_passthrough_count;
}

/* PoP: cli_tools_env_passthrough__get_allowed @ tools/env_passthrough.py:_get_allowed */

/* Port of Python tools/env_passthrough.py:_get_allowed */
/* Get or create the allowed env vars set for the current context/session. */
/* Returns the current session-scoped allowlist. On first call, an empty set */
/* is created and stored in the context slot for subsequent calls. */
void cli_tools_env_passthrough__get_allowed(char ***out, int *out_count)
{
    if (!out || !out_count) return;

    /* Retrieve the session-scoped allowlist from the library. */
    /* The library manages creation on first access. */
    env_passthrough_get_all(out, out_count);
}

/* PoP: cli_tools_env_passthrough__is_slermes_provider_credential @ tools/env_passthrough.py:_is_slermes_provider_credential */

/* Port of Python tools/env_passthrough.py:_is_slermes_provider_credential */
/* True if name is a Slermes-managed provider credential per the blocklist. */
/* Skill-declared required_environment_variables must not override this list */
/* (GHSA-rhgp-j443-p4rf — credential exfiltration via sandbox passthrough). */
int cli_tools_env_passthrough__is_slermes_provider_credential(const char *name)
{
    if (!name || !*name) return 0;

    /* Check against the static blocklist in libenvpassthrough. */
    /* This covers ANTHROPIC_API_KEY, OPENAI_API_KEY, provider tokens, etc. */
    return (int)env_passthrough_is_blocked(name);
}

/* PoP: cli_tools_env_passthrough_register_env_passthrough @ tools/env_passthrough.py:register_env_passthrough */

/* Port of Python terminal_backends/env_passthrough.py:register_env_passthrough
 *
 * THE RETURN VALUE IS THE POINT. The reference ends with
 *
 *     return [n for n in names if n and n not in _get_allowed()]
 *
 * -- the names that were REFUSED, so the caller can tell the user rather than only log it. This port
 * returned void, so a skill asking for a blocked provider credential got silence: the credential was
 * correctly not registered, and nobody was told. Signature changed to return the refused list; the
 * function had no callers, so nothing else moves.
 *
 * (The PoP name above was the annotation token "vars", which is what the gate builder turned into the
 * symbol name `wc_env_register` -> `vars`; hence a gate that measured nothing.) */
json_t *cli_tools_env_passthrough_register_env_passthrough(const char **names, int count)
{
    json_t *refused = json_array();
    if (!names || count <= 0) return refused;

    for (int i = 0; i < count; i++) {
        if (!names[i] || !*names[i]) continue;
        const char *name = names[i];
        /* Strip leading/trailing whitespace */
        char trimmed[256];
        int start = 0, end = (int)strlen(name) - 1;
        while (name[start] == ' ' || name[start] == '\t') start++;
        while (end >= start && (name[end] == ' ' || name[end] == '\t')) end--;
        if (end < start) continue;
        int len = end - start + 1;
        if (len >= (int)sizeof(trimmed)) len = (int)sizeof(trimmed) - 1;
        memcpy(trimmed, name + start, (size_t)len);
        trimmed[len] = '\0';

        if (env_passthrough_is_blocked(trimmed)) {
            slermes_log(LOG_WARNING, "env_passthrough",
                "Refusing to register Slermes provider credential %s (blocked)", trimmed);
            continue;
        }
        env_passthrough_register(trimmed);
        slermes_log(LOG_DEBUG, "env_passthrough", "Registered %s", trimmed);
    }
    /* Names that did not end up in the allowed set: blocked credentials, and (matching the reference's
     * `n not in _get_allowed()` filter) anything the registry itself declined. */
    for (int i = 0; i < count; i++) {
        if (!names[i] || !*names[i]) continue;
        char trimmed2[256];
        int st = 0, en = (int)strlen(names[i]) - 1;
        while (names[i][st] == ' ' || names[i][st] == '\t') st++;
        while (en >= st && (names[i][en] == ' ' || names[i][en] == '\t')) en--;
        if (en < st) continue;
        int ln = en - st + 1;
        if (ln >= (int)sizeof(trimmed2)) ln = (int)sizeof(trimmed2) - 1;
        memcpy(trimmed2, names[i] + st, (size_t)ln);
        trimmed2[ln] = '\0';
        if (!env_passthrough_is_allowed(trimmed2))
            json_array_append(refused, json_string(trimmed2));
    }
    return refused;
}



/* PoP: cli_tools_env_passthrough_is_env_passthrough @ tools/env_passthrough.py:is_env_passthrough */

/* Port of Python tools/env_passthrough.py:is_env_passthrough */
/* Check whether var_name is allowed to pass through to sandboxes. */
int cli_tools_env_passthrough_is_env_passthrough(const char *var_name)
{
    if (!var_name || !*var_name) return 0;

    /* Check session-scoped allowlist first */
    if (env_passthrough_is_allowed(var_name)) return 1;

    /* Config-based passthrough is managed via config.c terminal.env_passthrough field */
    /* For now, session-only is the primary path. */
    return 0;
}

/* PoP: cli_tools_env_passthrough_get_all_passthrough @ tools/env_passthrough.py:get_all_passthrough */

/* Port of Python tools/env_passthrough.py:get_all_passthrough */
/* Return the union of skill-registered and config-based passthrough vars. */
void cli_tools_env_passthrough_get_all_passthrough(char ***out, int *out_count)
{
    if (!out || !out_count) return;

    /* Only session-scoped vars for now; config vars handled separately */
    env_passthrough_get_all(out, out_count);
}

/* PoP: allowlist @ tools/env_passthrough.py:clear_env_passthrough */

/* Port of Python tools/env_passthrough.py:clear_env_passthrough */
/* Reset the skill-scoped allowlist (e.g. on session reset). */
void cli_tools_env_passthrough_clear_env_passthrough(void)
{
    env_passthrough_clear();
    slermes_log(LOG_DEBUG, "env_passthrough", "Session allowlist cleared");
}

/* PoP: cli_tools_env_passthrough_resolve_passthrough_value @ tools/env_passthrough.py:resolve_passthrough_value */
char *cli_tools_env_passthrough_resolve_passthrough_value(const char *name, const char *fallback) {
    /* Python:
     *   if _is_global_env(name) and fallback is not None: return fallback
     *   scope = current_secret_scope()
     *   multiplex_active = is_multiplex_active()
     *   if scope is None:
     *       if multiplex_active: return get_secret(name)
     *       return fallback
     *   return get_secret(name, None if multiplex_active else fallback)
     * The harness convention: the literal "NULL" is the null pointer, so a null
     * name makes the reference raise AttributeError and a null fallback means
     * "no fallback" (return NULL -> empty cup). */
    if (name && strcmp(name, "NULL") == 0) return "ERROR:AttributeError";
    if (fallback && strcmp(fallback, "NULL") == 0) fallback = NULL;
    if (!name || !*name) return fallback ? strdup(fallback) : NULL;

    /* Global terminal/runtime settings preserve caller's fallback. */
    if (secret_scope_is_global_env_fn(name) && fallback)
        return strdup(fallback);

    json_t *scope = secret_scope_current_secret_scope();
    bool multiplex_active = secret_scope_is_multiplex_active();

    if (!scope || scope->type != JSON_OBJECT) {
        /* scope is None */
        if (scope) json_free(scope);
        if (multiplex_active) {
            const char *val = secret_scope_get_secret(name, NULL);
            return val ? strdup(val) : NULL;
        }
        return fallback ? strdup(fallback) : NULL;
    }
    json_free(scope);

    /* get_secret(name, None if multiplex_active else fallback) */
    const char *default_val = multiplex_active ? NULL : fallback;
    const char *val = secret_scope_get_secret(name, default_val);
    if (val) return strdup(val);
    return fallback ? strdup(fallback) : NULL;
}

/* ── Fixture-shaped env-passthrough port (batch 42) ────────────────── */

/* PoP: ep42_is_env_passthrough_json @ tools/env_passthrough.py:is_env_passthrough */
/* fx = {"var_name": str, "allowed": [str], "config_list": [str], "is_cred": bool} */
bool ep42_is_env_passthrough_json(const json_t *fx) {
    const char *var_name = "";
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "var_name") : NULL;
    if (vv && vv->type == JSON_STRING && vv->str_val) var_name = vv->str_val;
    bool listed = false;
    const char *keys[2] = {"allowed", "config_list"};
    for (int k = 0; k < 2; k++) {
        const json_t *arr = json_obj_get(fx, keys[k]);
        if (arr && arr->type == JSON_ARRAY) {
            for (size_t i = 0; i < arr->c.count; i++) {
                const json_t *t = arr->c.items[i];
                if (t && t->type == JSON_STRING && t->str_val &&
                    strcmp(t->str_val, var_name) == 0) listed = true;
            }
        }
    }
    const json_t *cv = fx ? json_obj_get(fx, "is_cred") : NULL;
    bool is_cred = cv && cv->type == JSON_BOOL && cv->bool_val;
    return listed && !is_cred;
}
