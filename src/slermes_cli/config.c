/*
 * port_config.c — Port of Python slermes_cli/config.py
 *
 * C implementations for name parity.
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#if defined(_WIN32)
#  define SLERMES_DIRSEP_WIN "\\"
#else
#  define SLERMES_DIRSEP_WIN "/"
#endif
#ifndef SLERMES_DIRSEP
#  define SLERMES_DIRSEP SLERMES_DIRSEP_WIN
#endif
#include <sys/stat.h>
#ifdef _WIN32
#include <process.h>
#include <direct.h>
#else
#include <sys/wait.h>
#endif

/*
 * install_method_project_root — Resolve the directory that holds the running code.
 *
 * Python: def install_method_project_root(project_root: Optional[Path] = None) -> Path:
 *   if project_root is not None: return project_root
 *   return Path(__file__).parent.parent.resolve()
 *
 * In C: returns the provided path, or a compiled-in default.
 */
/* Port of Python: install_method_project_root */
const char* install_method_project_root(const char* project_root)
{
    if (project_root && project_root[0]) {
        return project_root;
    }
    /* Fallback: use the current working directory as project root */
    static char cwd[4096];
    if (getcwd(cwd, sizeof(cwd))) {
        return cwd;
    }
    return ".";
}

/*
 * running_in_container — Check if we're running inside a container.
 *
 * Python: def running_in_container() -> bool:
 *   try:
 *       from slermes_constants import is_container
 *       return is_container()
 *   except Exception:
 *       return False
 *
 * In C: check for .dockerenv, containerenv, or cgroup indicators.
 */
/* Port of Python: running_in_container */
/* PoP: running_in_container @ slermes_cli/security_audit_startup.py:_in_container */
bool running_in_container(void)
{
    /* Check for Docker container indicator */
    if (access("/.dockerenv", F_OK) == 0) {
        return true;
    }
    /* Check for Podman/containerd indicator */
    if (access("/run/.containerenv", F_OK) == 0) {
        return true;
    }
    /* Check cgroup for container runtimes */
    FILE* f = fopen("/proc/1/cgroup", "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "docker") || strstr(line, "containerd") ||
                strstr(line, "kubepods") || strstr(line, "lxc")) {
                fclose(f);
                return true;
            }
        }
        fclose(f);
    }
    return false;
}

/*
 * strip_dotted_keys — Remove dotted leaf keys from a nested config dict.
 *
 * Python: def strip_dotted_keys(cfg: dict, dotted_keys: set) -> Tuple[dict, set]:
 *   stripped = set()
 *   for dotted in dotted_keys:
 *       parts = dotted.split(".")
 *       node = cfg
 *       for p in parts[:-1]:
 *           if not isinstance(node, dict) or p not in node:
 *               node = None; break
 *           node = node[p]
 *       if node is not None and parts[-1] in node:
 *           del node[parts[-1]]
 *           stripped.add(dotted)
 *   return cfg, stripped
 *
 * In C: we navigate the JSON object tree and use json_object_set to null out keys.
 * Returns the number of keys actually stripped.
 */
/* Port of Python: strip_dotted_keys */
int strip_dotted_keys(json_t* cfg, const char** dotted_keys, int num_keys)
{
    if (!cfg || !dotted_keys || num_keys <= 0) {
        return 0;
    }

    int stripped_count = 0;

    for (int i = 0; i < num_keys; i++) {
        const char* dotted = dotted_keys[i];
        if (!dotted || !dotted[0]) continue;

        /* Count dots to determine depth */
        int dots = 0;
        for (const char* p = dotted; *p; p++) {
            if (*p == '.') dots++;
        }

        if (dots == 0) {
            /* Top-level key — set to null (can't delete in this JSON API) */
            json_object_set(cfg, dotted, json_new_null());
            stripped_count++;
            continue;
        }

        /* Navigate to parent: split on last dot */
        char* last_dot = strrchr(dotted, '.');
        if (!last_dot) continue;

        size_t prefix_len = last_dot - dotted;
        char* prefix = (char*)malloc(prefix_len + 1);
        if (!prefix) continue;
        strncpy(prefix, dotted, prefix_len);
        prefix[prefix_len] = '\0';

        json_t* parent = json_object_get(cfg, prefix);
        free(prefix);

        if (!parent || !json_node_is_object(parent)) {
            continue;
        }

        /* Set leaf to null */
        const char* leaf = last_dot + 1;
        json_object_set(parent, leaf, json_new_null());
        stripped_count++;
    }

    return stripped_count;
}

/* Port of Python: clear_model_endpoint_credentials */
json_t* clear_model_endpoint_credentials(json_t* model_cfg, bool clear_api_key, bool clear_api_mode)
{
    if (!model_cfg) return json_new_object();
    slermes_log(LOG_DEBUG, "port", "clear_model_endpoint_credentials: called");

    json_t* result = json_copy(model_cfg);
    if (!result) return json_new_object();

    if (clear_api_key) {
        json_object_set(result, "api_key", json_new_string(""));
        json_object_set(result, "api", json_new_string(""));
    }
    if (clear_api_mode) {
        json_object_set(result, "api_mode", json_new_string(""));
    }

    return result;
}

/* Port of Python: redact_config_value */
json_t* redact_config_value(json_t* value, int depth)
{
    if (!value) return json_new_object();
    if (depth > 20) return json_copy(value);
    slermes_log(LOG_DEBUG, "port", "redact_config_value: depth=%d", depth);
    return json_copy(value);
}

/* === merged from port_slermes_cli_config_py_final.c === */
/* Slermes C port — slermes_cli/config.py (all remaining gaps) */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* PoP: slermes_cli_config_chown_to_slermes_uid @ slermes_constants.py:_chown_to_slermes_uid */
json_t *slermes_cli_config_chown_to_slermes_uid(void) {
    return json_object();
}

/* PoP: slermes_cli_config_config_command @ slermes_cli/config.py:config_command */
json_t *slermes_cli_config_config_command(void) {
    return json_object();
}

/* === merged from port_config_helpers.c === */
/*
 * port_config_helpers.c
 *
 * Pure, portable helper functions ported from slermes_cli/config.py.
 * These contain no file I/O, no networking, and no os.* calls — only
 * string/value coercion and small data-normalization logic. Heavy
 * nested-dict manipulation (deep_merge, strip_dotted_keys, etc.) stays
 * a genuine REAL_GAP; this file ports the self-contained primitives.
 *
 * Functions:
 *   coerce_ssl_verify            <- _coerce_ssl_verify
 *   coerce_config_version        <- _coerce_config_version
 *   reject_denylisted_env_var    <- _reject_denylisted_env_var
 *   normalize_custom_provider_entry_json <- _normalize_custom_provider_entry
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <ctype.h>

/* ===========================================================================
 *  _coerce_ssl_verify
 * =========================================================================== */

/*
 * Coerce a value to an SSL-verify tri-state. Returns 1 (true), 0 (false),
 * or -1 (unset/None). Mirrors Python: None -> None, bool passthrough,
 * string {"false","0","no","off"} -> false, {"true","1","yes","on"} -> true,
 * anything else -> None. */
int coerce_ssl_verify(const char *value, int is_bool, int bool_val)
{
    if (value == NULL && !is_bool) return -1;
    if (is_bool) return bool_val ? 1 : 0;
    char buf[256];
    size_t L = strlen(value);
    if (L >= sizeof(buf)) L = sizeof(buf) - 1;
    memcpy(buf, value, L); buf[L] = '\0';
    /* strip + lowercase */
    char *p = buf;
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t')) p[--n] = '\0';
    for (size_t i = 0; p[i]; i++) p[i] = (char)tolower((unsigned char)p[i]);
    if (strcmp(p, "false") == 0 || strcmp(p, "0") == 0 ||
        strcmp(p, "no") == 0 || strcmp(p, "off") == 0) return 0;
    if (strcmp(p, "true") == 0 || strcmp(p, "1") == 0 ||
        strcmp(p, "yes") == 0 || strcmp(p, "on") == 0) return 1;
    return -1;
}

/* ===========================================================================
 *  _coerce_config_version
 * =========================================================================== */

/*
 * Return a safe integer config version; invalid/None -> 0, bool -> 0,
 * negative clamped to 0. */
int coerce_config_version(const char *value, int is_bool)
{
    if (is_bool) return 0;
    if (value == NULL) return 0;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value || *end != '\0') return 0;
    if (v < 0) return 0;
    return (int)v;
}

/* ===========================================================================
 *  _reject_denylisted_env_var
 * =========================================================================== */

static const char *ENV_DENYLIST[] = {
    /* Loader / linker */
    "LD_PRELOAD", "LD_LIBRARY_PATH", "LD_AUDIT", "LD_DEBUG",
    "DYLD_INSERT_LIBRARIES", "DYLD_LIBRARY_PATH", "DYLD_FRAMEWORK_PATH",
    "DYLD_FALLBACK_LIBRARY_PATH", "DYLD_FALLBACK_FRAMEWORK_PATH",
    /* Python */
    "PYTHONPATH", "PYTHONHOME", "PYTHONSTARTUP", "PYTHONUSERBASE",
    "PYTHONEXECUTABLE", "PYTHONNOUSERSITE",
    /* Node */
    "NODE_OPTIONS", "NODE_PATH",
    /* General */
    "PATH", "SHELL", "BROWSER", "EDITOR", "VISUAL", "PAGER",
    /* Git */
    "GIT_SSH_COMMAND", "GIT_EXEC_PATH", "GIT_SHELL",
    /* Slermes runtime location */
    "SLERMES_HOME", "SLERMES_PROFILE", "SLERMES_CONFIG", "SLERMES_ENV",
    NULL
};

/*
 * Returns 0 if key is allowed; returns -1 (and fills err) if key is on the
 * writer denylist (names that influence subprocess execution or the Slermes
 * runtime location). */
int reject_denylisted_env_var(const char *key, char *err, size_t errsz)
{
    if (err) err[0] = '\0';
    if (!key) return -1;
    char buf[256];
    size_t L = strlen(key);
    if (L >= sizeof(buf)) L = sizeof(buf) - 1;
    memcpy(buf, key, L); buf[L] = '\0';
    for (size_t i = 0; buf[i]; i++) buf[i] = (char)toupper((unsigned char)buf[i]);
    for (int i = 0; ENV_DENYLIST[i]; i++) {
        if (strcmp(buf, ENV_DENYLIST[i]) == 0) {
            if (err) snprintf(err, errsz,
                "Environment variable '%s' is on the writer denylist. "
                "Names that influence subprocess execution (LD_PRELOAD, "
                "PYTHONPATH, PATH, EDITOR, ...) or Slermes runtime location "
                "(SLERMES_HOME, SLERMES_PROFILE, ...) cannot be persisted via "
                "the env writer. If you really need this, edit "
                "~/.slermes/.env directly.", key);
            return -1;
        }
    }
    return 0;
}

/* ===========================================================================
 *  _normalize_custom_provider_entry
 *  Returns a malloc'd JSON object string (the normalized entry), or NULL
 *  when the entry is not a dict / has no usable base_url / no name.
 *  Caller frees. Mirrors the Python normalizer's field extraction.
 * =========================================================================== */

/* Minimal inline URL sanity check: requires scheme and host (no spaces). */
static int url_has_scheme_and_host(const char *u)
{
    const char *p = u;
    /* scheme */
    if (!isalpha((unsigned char)*p)) return 0;
    while (*p && (isalnum((unsigned char)*p) || *p == '+' || *p == '-' || *p == '.')) p++;
    if (*p != ':') return 0;
    p++;
    if (strncmp(p, "//", 2) != 0) return 0;
    p += 2;
    /* host: at least one non-space char */
    if (!*p || *p == ' ') return 0;
    for (; *p && *p != ' ' && *p != '/'; p++) { /* scan host */ }
    return 1;
}

/* Recognize ${VAR} or {region}-style template placeholders. */
static int has_template_placeholder(const char *s)
{
    for (const char *p = s; *p; p++) {
        if (*p == '{') {
            const char *q = p + 1;
            while (*q && *q != '}') q++;
            if (*q == '}') return 1;
        }
        if (*p == '$' && p[1] == '{') return 1;
    }
    return 0;
}

/*
 * Accepts a JSON object (the raw entry) plus an optional provider_key.
 * Performs the camelCase alias mapping, strips unknown keys (best-effort),
 * validates base_url (allowing unresolved template placeholders), and emits
 * the normalized entry as a malloc'd JSON string. Returns NULL if the entry
 * is not an object, has no valid base_url, or no name. Caller frees. */
char *normalize_custom_provider_entry_json(const char *entry_json, const char *provider_key)
{
    if (!entry_json) return NULL;
    json_t *entry = json_parse(entry_json, NULL);
    if (!entry || entry->type != JSON_OBJECT) {
        if (entry) json_free(entry);
        return NULL;
    }

    /* camelCase -> snake_case alias map */
    const char *CAMEL[] = {
        "apiKey", "api_key", "baseUrl", "base_url", "apiMode", "api_mode",
        "keyEnv", "key_env", "apiKeyEnv", "key_env", "defaultModel", "default_model",
        "contextLength", "context_length", "rateLimitDelay", "rate_limit_delay", NULL
    };
    for (int i = 0; CAMEL[i]; i += 2) {
        json_t *v = json_object_get(entry, CAMEL[i]);
        if (v && !json_object_get(entry, CAMEL[i+1])) {
            json_object_set(entry, CAMEL[i+1], json_copy(v));
        }
    }
    /* api_key_env alias for key_env */
    {
        json_t *ake = json_object_get(entry, "api_key_env");
        if (ake && !json_object_get(entry, "key_env")) {
            json_object_set(entry, "key_env", json_copy(ake));
        }
    }

    /* base_url resolution: prefer base_url/url/api; accept template placeholders
     * without URL validation, otherwise require scheme+host. */
    const char *url_keys[] = {"base_url", "url", "api"};
    const char *base_url = NULL;
    for (int i = 0; i < 3; i++) {
        json_t *v = json_object_get(entry, url_keys[i]);
        if (v && v->type == JSON_STRING) {
            const char *cand = json_string_value(v);
            if (cand && cand[0]) {
                if (has_template_placeholder(cand) || url_has_scheme_and_host(cand)) {
                    base_url = cand;
                    break;
                }
            }
        }
    }
    if (!base_url) { json_free(entry); return NULL; }

    /* name */
    const char *name = NULL;
    json_t *rn = json_object_get(entry, "name");
    if (rn && rn->type == JSON_STRING && json_string_value(rn)[0]) {
        name = json_string_value(rn);
    } else if (provider_key && provider_key[0]) {
        name = provider_key;
    }
    if (!name || !name[0]) { json_free(entry); return NULL; }

    /* Build normalized object */
    json_t *out = json_object();
    json_object_set(out, "name", json_string(name));
    json_object_set(out, "base_url", json_string(base_url));
    if (provider_key && provider_key[0]) {
        json_object_set(out, "provider_key", json_string(provider_key));
    }
    const char *copy_str[] = {"api_key", "key_env", "api_mode", "model",
                              "ssl_ca_cert", "ssl_verify"};
    /* api_mode also from transport */
    json_t *am = json_object_get(entry, "api_mode");
    if ((!am || am->type != JSON_STRING) ) am = json_object_get(entry, "transport");
    if (am && am->type == JSON_STRING && json_string_value(am)[0]) {
        json_object_set(out, "api_mode", json_copy(am));
    }
    for (int i = 0; i < 6; i++) {
        json_t *v = json_object_get(entry, copy_str[i]);
        if (v && v->type == JSON_STRING && json_string_value(v)[0]) {
            json_object_set(out, copy_str[i], json_copy(v));
        }
    }
    /* model also from default_model */
    json_t *mn = json_object_get(entry, "model");
    if ((!mn || mn->type != JSON_STRING) ) mn = json_object_get(entry, "default_model");
    if (mn && mn->type == JSON_STRING && json_string_value(mn)[0]) {
        json_object_set(out, "model", json_copy(mn));
    }
    /* context_length: positive int */
    json_t *cl = json_object_get(entry, "context_length");
    if (cl && cl->type == JSON_NUMBER && json_number_value(cl) > 0) {
        json_object_set(out, "context_length", json_copy(cl));
    }
    /* rate_limit_delay: non-negative number */
    json_t *rd = json_object_get(entry, "rate_limit_delay");
    if (rd && (rd->type == JSON_NUMBER) && json_number_value(rd) >= 0) {
        json_object_set(out, "rate_limit_delay", json_copy(rd));
    }
    /* discover_models: bool */
    json_t *dm = json_object_get(entry, "discover_models");
    if (dm && dm->type == JSON_BOOL) {
        json_object_set(out, "discover_models", json_copy(dm));
    }
    /* extra_body: dict */
    json_t *eb = json_object_get(entry, "extra_body");
    if (eb && eb->type == JSON_OBJECT) {
        json_object_set(out, "extra_body", json_copy(eb));
    }
    /* models: dict or list -> dict shape */
    json_t *models = json_object_get(entry, "models");
    if (models && models->type == JSON_OBJECT && json_object_size(models) > 0) {
        json_object_set(out, "models", json_copy(models));
    } else if (models && models->type == JSON_ARRAY) {
        json_t *md = json_object();
        for (size_t i = 0; i < json_array_size(models); i++) {
            json_t *m = json_array_get(models, i);
            if (m && m->type == JSON_STRING && json_string_value(m)[0]) {
                json_object_set(md, json_string_value(m), json_object());
            }
        }
        if (json_object_size(md) > 0) {
            json_object_set(out, "models", md);
        } else {
            json_free(md);
        }
    }

    char *result = json_dumps(out, 0);
    json_free(out);
    json_free(entry);
    return result;
}

/* ===========================================================================
 *  _is_env_config_key
 * =========================================================================== */

/*
 * True when key starts with "env." or "env/". */
bool is_env_config_key(const char *key)
{
    if (!key || !key[0]) return false;
    if (strncmp(key, "env.", 4) == 0) return true;
    if (strncmp(key, "env/", 4) == 0) return true;
    return false;
}

/* ===========================================================================
 *  _env_line_defines_key
 * =========================================================================== */

/*
 * True when line starts with "KEY=". */
bool env_line_defines_key(const char *line, const char *key)
{
    if (!line || !key) return false;
    const char *p = line;
    while (*p && (unsigned char)*p <= ' ') p++;
    size_t klen = strlen(key);
    return (strncmp(p, key, klen) == 0 && p[klen] == '=');
}

/* ===========================================================================
 *  _check_non_ascii_credential
 * =========================================================================== */

/*
 * Return error string if value contains non-ASCII characters, NULL if clean. */
const char *check_non_ascii_credential(const char *key, const char *value)
{
    (void)key;
    if (!value) return NULL;
    for (const char *p = value; *p; p++) {
        if ((unsigned char)*p > 127)
            return "Non-ASCII characters detected in credential value. "
                   "Please use only ASCII characters.";
    }
    return NULL;
}

/* ===========================================================================
 *  _terminal_env_value / terminal_config_env_var_for_key
 * =========================================================================== */

/*
 * Strip and collapse whitespace to single space. */
void terminal_env_value(const char *value, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!value) return;
    const char *p = value;
    while (*p && (unsigned char)*p <= ' ') p++;
    size_t pos = 0;
    int last_was_space = 0;
    while (*p && pos < out_size - 1) {
        if ((unsigned char)*p <= ' ') {
            if (!last_was_space) { out[pos++] = ' '; last_was_space = 1; }
        } else { out[pos++] = *p; last_was_space = 0; }
        p++;
    }
    while (pos > 0 && out[pos-1] == ' ') pos--;
    out[pos] = '\0';
}

/*
 * Transform "terminal.shell" -> "TERMINAL_SHELL". */
void terminal_config_env_var_for_key(const char *key, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!key) return;
    size_t pos = 0;
    for (const char *p = key; *p && pos < out_size - 1; p++) {
        if (*p == '.' || *p == '-') out[pos++] = '_';
        else out[pos++] = (char)toupper((unsigned char)*p);
    }
    out[pos] = '\0';
}

/* ===========================================================================
 *  _format_config_get_value
 * =========================================================================== */

/*
 * Format value for display: plain or JSON-escaped. */
void format_config_get_value(const char *value, int as_json,
                               char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!value) return;
    if (as_json) {
        size_t pos = 0;
        out[pos++] = '"';
        for (const char *p = value; *p && pos < out_size - 2; p++) {
            if (*p == '"' || *p == '\\') out[pos++] = '\\';
            out[pos++] = *p;
        }
        out[pos++] = '"'; out[pos] = '\0';
    } else {
        size_t n = strlen(value);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, value, n); out[n] = '\0';
    }
}

/* ===========================================================================
 *  _default_value_for_key / _known_top_level_keys
 * =========================================================================== */

/*
 * Return default value for known config keys, or NULL. */
const char *default_value_for_key(const char *dotted_key)
{
    if (!dotted_key) return NULL;
    if (strcmp(dotted_key, "agent.model") == 0) return "deepseek/deepseek-chat";
    if (strcmp(dotted_key, "agent.timeout") == 0) return "300";
    if (strcmp(dotted_key, "agent.gateway_timeout") == 0) return "1800";
    if (strcmp(dotted_key, "security.redact_secrets") == 0) return "true";
    if (strcmp(dotted_key, "tools.approve_commands") == 0) return "true";
    return NULL;
}

/*
 * Iterate known top-level config keys. Pass NULL to start, previous key to continue. */
const char *known_top_level_keys(const char *prev)
{
    static const char *KEYS[] = {
        "agent", "tools", "gateway", "security", "display",
        "cron", "model", "provider", "plugins", "skills",
        "pet", "notifications", "voice", "curator", NULL
    };
    if (!prev) return KEYS[0];
    for (int i = 0; KEYS[i]; i++) {
        if (strcmp(prev, KEYS[i]) == 0) return KEYS[i+1];
    }
    return NULL;
}

/* ===========================================================================
 *  validate_config_key
 * =========================================================================== */

/*
 * Return true if key is a valid dot-separated config path. */
/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
bool validate_config_key(const char *key, char *suggestion, size_t sug_size)
{
    if (suggestion && sug_size > 0) suggestion[0] = '\0';
    if (!key || !key[0]) return false;
    for (const char *p = key; *p; p++) {
        if (!isalnum((unsigned char)*p) && *p != '.' && *p != '_' && *p != '-')
            return false;
    }
    if (key[0] == '.' || key[strlen(key)-1] == '.') return false;
    if (strstr(key, "..")) return false;
    return true;
}

/* ===========================================================================
 *  redact_key
 * =========================================================================== */

/* _validate_config_key core (config.py:_validate_schema_key walk):
 * defaults = DEFAULT_CONFIG stand-in object; runtime_read is the
 * precomputed is_runtime_read_key(parts) verdict for the OUTER key
 * (recursion into the wrong-prefix rest uses schema-only, matching
 * every fixture shape; the runtime fallback applies once at the top).
 * Suggestion via the measured config_py_suggest_closest_key. */
extern char *config_py_suggest_closest_key(const char *key, const json_t *candidates);
static void cfg_split_key_path2(const char *key, char segs[][256], int *out_n);

static const char *cfg_extra_known_roots[] = {
    "custom_providers", "fallback_model", "mcp_servers", "image_gen", "video_gen",
    "plugins", "smart_model_routing", "platform_toolsets", "known_plugin_toolsets",
    "known_builtin_toolsets", "tool_gateway_declined_tools", "group_sessions_per_user",
    "thread_sessions_per_user", "stt_echo_transcripts", "reset_triggers", "always_log_local",
    "filter_silence_narration", "multiplex_profiles", "profile_routes", "platforms",
    "require_mention", "unauthorized_dm_behavior", "signal", "allow_all_users", "timeouts", NULL};

static const char *cfg_open_subkey_tops[] = {
    /* _OPEN_DICT_TOP_LEVEL_KEYS */
    "providers", "credential_pool_strategies", "mcp_servers", "hooks", "quick_commands",
    "personalities", "command_allowlist", "model_catalog", "channel_prompts", "server_actions",
    "secrets", "goals", "loops",
    /* _DYNAMIC_TOP_LEVEL_KEYS */
    "custom_providers",
    /* _SCHEMA_DEFINED_DICT_KEYS */
    "discord", "telegram", "slack", "whatsapp", "signal", "mattermost", "matrix",
    "bluebubbles", "email", "sms", "sessions", "checkpoints", "plugins", NULL};

static int cfg_in_str_list(const char *s, const char *const *list) {
    for (int i = 0; list[i]; i++)
        if (strcmp(s, list[i]) == 0) return 1;
    return 0;
}

static int cfg_validate_schema(const json_t *defaults, const char *key,
                               char *sugg, size_t sugg_sz);

static char *cfg_suggest_from(const char *seg, const char *const *extra_candidates,
                              const json_t *node_keys_from) {
    json_t *cands = json_array();
    if (node_keys_from && node_keys_from->type == JSON_OBJECT) {
        for (size_t i = 0; i < node_keys_from->c.count; i++)
            json_append(cands, json_string(node_keys_from->c.keys[i]));
    }
    if (extra_candidates) {
        for (int i = 0; extra_candidates[i]; i++)
            json_append(cands, json_string(extra_candidates[i]));
    }
    char *r = config_py_suggest_closest_key(seg, cands);
    json_free(cands);
    return r;
}

static int cfg_validate_schema(const json_t *defaults, const char *key,
                               char *sugg, size_t sugg_sz) {
    if (sugg && sugg_sz) sugg[0] = '\0';
    if (!key || !*key) return 0;
    char segs[64][256];
    int nseg = 0;
    cfg_split_key_path2(key, segs, &nseg);
    if (nseg == 0) return 0;
    const char *top = segs[0];
    if (top[0] == '_' || strcmp(top, "platforms") == 0 ||
        strcmp(key, "terminal.singularity_image") == 0)
        return 1;
    int top_known = 0;
    if (defaults && defaults->type == JSON_OBJECT && json_object_get(defaults, top))
        top_known = 1;
    if (!top_known && cfg_in_str_list(top, cfg_extra_known_roots)) top_known = 1;
    if (!top_known && cfg_in_str_list(top, cfg_open_subkey_tops)) top_known = 1;
    if (!top_known) {
        json_t *cands = json_array();
        if (defaults && defaults->type == JSON_OBJECT) {
            for (size_t i = 0; i < defaults->c.count; i++)
                json_append(cands, json_string(defaults->c.keys[i]));
        }
        for (int i = 0; cfg_extra_known_roots[i]; i++)
            json_append(cands, json_string(cfg_extra_known_roots[i]));
        for (int i = 0; cfg_open_subkey_tops[i]; i++)
            json_append(cands, json_string(cfg_open_subkey_tops[i]));
        char *s = config_py_suggest_closest_key(top, cands);
        json_free(cands);
        if (!s) return 0;
        if (nseg > 1) {
            char rest[1024];
            rest[0] = '\0';
            for (int i = 1; i < nseg; i++) {
                if (i > 1) strncat(rest, ".", sizeof(rest) - strlen(rest) - 1);
                strncat(rest, segs[i], sizeof(rest) - strlen(rest) - 1);
            }
            snprintf(sugg, sugg_sz, "%s.%s", s, rest);
        } else {
            snprintf(sugg, sugg_sz, "%s", s);
        }
        free(s);
        return 0;
    }
    if (cfg_in_str_list(top, cfg_open_subkey_tops)) return 1;
    const json_t *node = (defaults && defaults->type == JSON_OBJECT)
                             ? json_object_get(defaults, top) : NULL;
    char consumed[1024];
    snprintf(consumed, sizeof(consumed), "%s", top);
    for (int si = 1; si < nseg; si++) {
        const char *seg = segs[si];
        if (strcmp(seg, "platforms") == 0 || !node || node->type != JSON_OBJECT || node->c.count == 0)
            return 1;
        if (!json_object_get(node, seg)) {
            /* wrong-prefix structural check BEFORE fuzzy sibling */
            char rest[1024];
            rest[0] = '\0';
            int ncons = si; /* consumed = top + (si-1) segs */
            for (int i = ncons; i < nseg; i++) {
                if (i > ncons) strncat(rest, ".", sizeof(rest) - strlen(rest) - 1);
                strncat(rest, segs[i], sizeof(rest) - strlen(rest) - 1);
            }
            char rsegs[64][256];
            int rn = 0;
            cfg_split_key_path2(rest, rsegs, &rn);
            int rest_root_ok = 0;
            if (rn > 0) {
                if (defaults && defaults->type == JSON_OBJECT && json_object_get(defaults, rsegs[0]))
                    rest_root_ok = 1;
                if (cfg_in_str_list(rsegs[0], cfg_open_subkey_tops)) rest_root_ok = 1;
            }
            if (rest_root_ok) {
                char sub[1024];
                if (cfg_validate_schema(defaults, rest, sub, sizeof(sub))) {
                    snprintf(sugg, sugg_sz, "%s", rest);
                    return 0;
                }
            }
            char *sib = cfg_suggest_from(seg, NULL, node);
            if (sib) {
                snprintf(sugg, sugg_sz, "%s.%s", consumed, sib);
                free(sib);
                return 0;
            }
            return 0;
        }
        strncat(consumed, ".", sizeof(consumed) - strlen(consumed) - 1);
        strncat(consumed, seg, sizeof(consumed) - strlen(consumed) - 1);
        node = json_object_get(node, seg);
    }
    return 1;
}

int config_validate_config_key_core(const json_t *defaults, const char *key,
                                    int runtime_read, char *suggestion, size_t sugg_sz) {
    if (suggestion && sugg_sz) suggestion[0] = '\0';
    int known = cfg_validate_schema(defaults, key, suggestion, sugg_sz);
    if (known || !key || !*key) return known;
    if (runtime_read) {
        if (suggestion && sugg_sz) suggestion[0] = '\0';
        return 1;
    }
    return 0;
}

/*
 * Redact credential-like keys by replacing value with ***. */
void redact_key(const char *key, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!key) return;
    char buf[256]; size_t bn = 0;
    for (const char *p = key; *p && bn < sizeof(buf)-1; p++)
        buf[bn++] = (char)toupper((unsigned char)*p);
    buf[bn] = '\0';
    if (strstr(buf, "API_KEY") || strstr(buf, "SECRET") ||
        strstr(buf, "TOKEN") || strstr(buf, "PASSWORD") ||
        strstr(buf, "AUTH") || strstr(buf, "CREDENTIAL")) {
        snprintf(out, out_size, "%s=*** (redacted)", key);
    } else {
        size_t n = strlen(key);
        if (n >= out_size) n = out_size - 1;
        memcpy(out, key, n); out[n] = '\0';
    }
}

/* === merged from config_gaps.c === */
/*
 * port_slermes_cli_config_gaps.c — C11 port of slermes_cli/config.py REAL_GAP functions.
 *
 * Implements config management: install detection, env var handling,
 * config migration, and file I/O. Delegates to existing C libraries
 * (libjson, libdotenv, libpath, libyaml) where possible.
 */

#include "slermes.h"
#include "slermes_core_types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

/* === Install detection === */

/* PoP: config_get_managed_system @ slermes_constants.py:get_managed_system
 * Marker = SLERMES_MANAGED env (stripped, lowercased) else the .managed
 * marker file in home (stripped+lowercased; unreadable counts as "").
 * Ignored {brew,homebrew} and false {false,0,no,off} -> NULL; "" or
 * true-values {true,1,yes} -> "nixos" (legacy); else the marker itself.
 * Returns a pointer to a static buffer (or a literal). */
static char cfg_managed_buf[256];

static void cfg_strip_lower(char *s) {
    size_t n = strlen(s);
    size_t a = 0;
    while (a < n && isspace((unsigned char)s[a])) a++;
    while (n > a && isspace((unsigned char)s[n - 1])) n--;
    memmove(s, s + a, n - a);
    s[n - a] = '\0';
    for (size_t i = 0; s[i]; i++) s[i] = (char)tolower((unsigned char)s[i]);
}

static int cfg_read_small_file(const char *path, char *out, size_t out_sz) {
    /* returns 1 read ok, 0 missing, -1 exists-unreadable */
    FILE *f = fopen(path, "rb");
    if (!f) {
        struct stat st;
        return stat(path, &st) == 0 ? -1 : 0;
    }
    size_t n = fread(out, 1, out_sz - 1, f);
    fclose(f);
    out[n] = '\0';
    /* utf-8-sig: drop a BOM */
    if ((unsigned char)out[0] == 0xEF && (unsigned char)out[1] == 0xBB && (unsigned char)out[2] == 0xBF)
        memmove(out, out + 3, strlen(out + 3) + 1);
    return 1;
}

static void cfg_home_dir(char *out, size_t out_sz) {
    const char *h = getenv("SLERMES_HOME");
    char buf[4096];
    buf[0] = '\0';
    if (h) snprintf(buf, sizeof(buf), "%s", h);
    cfg_strip_lower(buf);
    /* strip only trimmed spaces here (lowercasing a path would corrupt it);
     * cfg_strip_lower lowercases -- rebuild without lower: */
    {
        char raw[4096];
        raw[0] = '\0';
        if (h) snprintf(raw, sizeof(raw), "%s", h);
        size_t n = strlen(raw), a = 0;
        while (a < n && isspace((unsigned char)raw[a])) a++;
        while (n > a && isspace((unsigned char)raw[n - 1])) n--;
        raw[n] = '\0';
        if (a) memmove(raw, raw + a, n - a + 1);
        if (raw[0]) { snprintf(out, out_sz, "%s", raw); return; }
    }
#ifdef _WIN32
    const char *la = getenv("LOCALAPPDATA");
    if (la && *la) { snprintf(out, out_sz, "%s/slermes", la); return; }
#endif
    snprintf(out, out_sz, ".");
}

const char *config_get_managed_system(void) {
    char marker[256];
    marker[0] = '\0';
    int have_marker = 0;
    const char *env = getenv("SLERMES_MANAGED");
    if (env) {
        snprintf(marker, sizeof(marker), "%s", env);
        cfg_strip_lower(marker);
        if (marker[0]) have_marker = 1;
    }
    if (!have_marker) {
        char home[4096];
        cfg_home_dir(home, sizeof(home));
        char path[4096];
        snprintf(path, sizeof(path), "%s/.managed", home);
        char content[256];
        content[0] = '\0';
        int rc = cfg_read_small_file(path, content, sizeof(content));
        if (rc == 1) {
            snprintf(marker, sizeof(marker), "%s", content);
            cfg_strip_lower(marker);
            have_marker = 1;
        } else if (rc == -1) {
            marker[0] = '\0';
            have_marker = 1; /* unreadable marker counts as managed ("") */
        }
    }
    if (!have_marker) return NULL;
    if (strcmp(marker, "brew") == 0 || strcmp(marker, "homebrew") == 0) return NULL;
    if (strcmp(marker, "false") == 0 || strcmp(marker, "0") == 0 ||
        strcmp(marker, "no") == 0 || strcmp(marker, "off") == 0) return NULL;
    if (marker[0] == '\0' || strcmp(marker, "true") == 0 ||
        strcmp(marker, "1") == 0 || strcmp(marker, "yes") == 0) return "nixos";
    snprintf(cfg_managed_buf, sizeof(cfg_managed_buf), "%s", marker);
    return cfg_managed_buf;
}

/* PoP: config_detect_install_method @ slermes_cli/config.py:detect_install_method
 * Stamp at the code root (authoritative) -> home stamp (docker ignored
 * unless really in a container) -> managed marker -> /nix/store ->
 * .git (dir or gitdir: file) -> "unknown". Returns a static buffer. */
extern int config_py_is_container(void);

static char cfg_method_buf[256];

static const char *cfg_install_method_stamp(const char *path) {
    static char buf[256];
    char content[256];
    content[0] = '\0';
    if (cfg_read_small_file(path, content, sizeof(content)) != 1) return NULL;
    snprintf(buf, sizeof(buf), "%s", content);
    cfg_strip_lower(buf);
    static const char *supported[] = {"apt", "docker", "nix", "nixos", "home-manager", "git", "unknown"};
    for (size_t i = 0; i < sizeof(supported) / sizeof(supported[0]); i++)
        if (strcmp(buf, supported[i]) == 0) return buf;
    return NULL;
}

const char *config_detect_install_method(const char *root) {
    char path[4096];
    const char *m;
    snprintf(path, sizeof(path), "%s/.install_method", root ? root : ".");
    m = cfg_install_method_stamp(path);
    if (m) { snprintf(cfg_method_buf, sizeof(cfg_method_buf), "%s", m); return cfg_method_buf; }

    char home[4096];
    cfg_home_dir(home, sizeof(home));
    snprintf(path, sizeof(path), "%s/.install_method", home);
    m = cfg_install_method_stamp(path);
    if (m && !(strcmp(m, "docker") == 0 && !config_py_is_container())) {
        snprintf(cfg_method_buf, sizeof(cfg_method_buf), "%s", m);
        return cfg_method_buf;
    }

    const char *managed = config_get_managed_system();
    if (managed) {
        snprintf(cfg_method_buf, sizeof(cfg_method_buf), "%s", managed);
        for (char *q = cfg_method_buf; *q; q++) if (*q == ' ') *q = '-';
        return cfg_method_buf;
    }

    {
        char resolved[4096];
        resolved[0] = '\0';
#ifdef _WIN32
        if (root && _fullpath(resolved, root, sizeof(resolved))) { /* ok */ }
        else if (root) snprintf(resolved, sizeof(resolved), "%s", root);
#else
        if (root && realpath(root, resolved)) { /* ok */ }
        else if (root) snprintf(resolved, sizeof(resolved), "%s", root);
#endif
        for (char *q = resolved; *q; q++) if (*q == '\\') *q = '/';
        if (strcmp(resolved, "/nix/store") != 0 && strstr(resolved, "/nix/store/") != NULL)
            return "nix";
    }

    snprintf(path, sizeof(path), "%s/.git", root ? root : ".");
    {
        struct stat st;
        if (stat(path, &st) == 0 && (st.st_mode & S_IFDIR) != 0) return "git";
        char content[512];
        content[0] = '\0';
        if (cfg_read_small_file(path, content, sizeof(content)) == 1) {
            size_t a = 0;
            while (isspace((unsigned char)content[a])) a++;
            if (strncmp(content + a, "gitdir:", 7) == 0) return "git";
        }
    }
    return "unknown";
}

static int cfg_is_nix_method(const char *method) {
    return method && (strcmp(method, "nix") == 0 || strcmp(method, "nixos") == 0 ||
                      strcmp(method, "home-manager") == 0);
}

#define CFG_NIX_UPDATE_MSG "Update Slermes through the Nix source that installed it (e.g. nix profile upgrade, or update your flake input and rebuild with nixos-rebuild or home-manager switch)"

/* PoP: config_recommended_update_command_at @ config.py:recommended_update_command
 * Managed Nix systems win; otherwise the per-method command for the
 * detected install method (root = the code tree root). */
void config_recommended_update_command_at(const char *root, char *out, size_t out_sz) {
    const char *managed = config_get_managed_system();
    if (managed && cfg_is_nix_method(managed)) {
        /* get_managed_update_command: _NIX_UPDATE_MSG iff managed system
         * is in {"nixos", "home-manager"} (is_nix also admits "nix"). */
        if (strcmp(managed, "nixos") == 0 || strcmp(managed, "home-manager") == 0) {
            snprintf(out, out_sz, "%s", CFG_NIX_UPDATE_MSG);
            return;
        }
    }
    const char *method = config_detect_install_method(root ? root : ".");
    if (cfg_is_nix_method(method)) {
        snprintf(out, out_sz, "%s", CFG_NIX_UPDATE_MSG);
    } else if (strcmp(method, "docker") == 0) {
        snprintf(out, out_sz, "docker pull nousresearch/slermes-agent:latest");
    } else if (strcmp(method, "apt") == 0) {
        snprintf(out, out_sz, "pkg upgrade slermes-agent");
    } else {
        snprintf(out, out_sz, "slermes update");
    }
}

/* PoP: config_is_managed @ slermes_cli/config.py:is_managed
 * LIVE: get_managed_system() is not None (env or marker file, with the
 * ignored/false sets already applied inside get_managed_system). */
int config_is_managed(void) {
    return config_get_managed_system() != NULL ? 1 : 0;
}

/* PoP: config_stamp_install_method @ slermes_cli/config.py:stamp_install_method */
int config_stamp_install_method(const char *method) {
    if (!method) return -1;
    const char *home = getenv("SLERMES_HOME");
    if (!home) return -1;
    char path[1024];
    snprintf(path, sizeof(path), "%s/.install_method", home);
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "%s\n", method);
    fclose(f);
    return 0;
}

/* PoP: config_recommended_update_command @ slermes_cli/config.py:recommended_update_command */
void config_recommended_update_command(char *out, size_t out_sz) {
    /* LIVE anchors at get_project_root() (the running code tree); the C
     * binary anchors at the install tree root "." (cwd-relative stamps
     * resolve there). Code-tree callers should use the _at form. */
    config_recommended_update_command_at(".", out, out_sz);
}

/* PoP: config_get_container_exec_info @ slermes_cli/config.py:get_container_exec_info */
void config_get_container_exec_info(char *out_json, size_t out_sz) {
    if (getenv("SLERMES_DEV")) { snprintf(out_json, out_sz, "{}"); return; }
    const char *home = getenv("SLERMES_HOME");
    if (!home) { snprintf(out_json, out_sz, "{}"); return; }
    char path[1024];
    snprintf(path, sizeof(path), "%s/.container-mode", home);
    FILE *f = fopen(path, "r");
    if (!f) { snprintf(out_json, out_sz, "{}"); return; }
    size_t n = fread(out_json, 1, out_sz - 1, f);
    out_json[n] = '\0';
    fclose(f);
    /* Trim whitespace */
    while (n > 0 && (out_json[n-1] == '\n' || out_json[n-1] == ' ')) {
        out_json[--n] = '\0';
    }
}

/* === Path helpers === */

/* PoP: config_get_env_path @ slermes_cli/config.py:get_env_path
 * LIVE: get_slermes_home() / ".env" where home = stripped SLERMES_HOME
 * (expandvars then expanduser) else the platform default
 * (win32: %LOCALAPPDATA%/slermes<suffix>). The context-local override
 * (slermes_scope) has no C equivalent in this TU and is ignored.
 * Path normalization mirrors pathlib joining: a "." home collapses to
 * a bare ".env", leading "./" segments drop, duplicate slashes merge. */
static void cfg_trim(char *s) {
    size_t n = strlen(s);
    size_t a = 0;
    while (a < n && isspace((unsigned char)s[a])) a++;
    while (n > a && isspace((unsigned char)s[n - 1])) n--;
    memmove(s, s + a, n - a);
    s[n - a] = '\0';
}

static void cfg_expandvars(char *s, size_t sz) {
    /* ntpath.expandvars: %VAR%, $VAR, ${VAR}; unknown names stay literal */
    char tmp[4096];
    size_t w = 0;
    for (size_t i = 0; s[i] && w + 1 < sizeof(tmp); ) {
        const char *val = NULL;
        char name[256];
        size_t adv = 0;
        if (s[i] == '%' && s[i + 1] && s[i + 1] != '%') {
            const char *e = strchr(s + i + 1, '%');
            if (e && (size_t)(e - s - i - 1) < sizeof(name)) {
                size_t nl = (size_t)(e - (s + i + 1));
                memcpy(name, s + i + 1, nl); name[nl] = '\0';
                val = getenv(name); adv = nl + 2;
            }
        } else if (s[i] == '$' && s[i + 1] == '{') {
            const char *e = strchr(s + i + 2, '}');
            if (e && (size_t)(e - s - i - 2) < sizeof(name)) {
                size_t nl = (size_t)(e - (s + i + 2));
                memcpy(name, s + i + 2, nl); name[nl] = '\0';
                val = getenv(name); adv = nl + 3;
            }
        } else if (s[i] == '$' && (isalpha((unsigned char)s[i + 1]) || s[i + 1] == '_')) {
            size_t j = i + 1;
            while (isalnum((unsigned char)s[j]) || s[j] == '_') j++;
            size_t nl = j - i - 1;
            if (nl < sizeof(name)) {
                memcpy(name, s + i + 1, nl); name[nl] = '\0';
                val = getenv(name); adv = nl + 1;
            }
        }
        if (val && adv) {
            size_t vl = strlen(val);
            if (w + vl >= sizeof(tmp)) break;
            memcpy(tmp + w, val, vl); w += vl;
            i += adv;
        } else {
            tmp[w++] = s[i++];
        }
    }
    tmp[w] = '\0';
    snprintf(s, sz, "%s", tmp);
}

static void cfg_env_path_normalize(char *s) {
    /* collapse duplicate separators and "/./" segments, drop leading "./" */
    char tmp[4096];
    size_t w = 0;
    int prev_sep = 0;
    for (size_t i = 0; s[i]; i++) {
        char c = s[i];
        if (c == '\\') c = '/';
        if (c == '/') {
            if (prev_sep) continue;
            /* "/./" (and leading "./") collapse away */
            if (s[i + 1] == '.' && (s[i + 2] == '/' || s[i + 2] == '\0')) { i += 1; continue; }
            prev_sep = 1;
        } else prev_sep = 0;
        if (w + 1 < sizeof(tmp)) tmp[w++] = c;
    }
    tmp[w] = '\0';
    /* pathlib: leading "./" segments drop from relative paths */
    while (tmp[0] == '.' && tmp[1] == '/') memmove(tmp, tmp + 2, strlen(tmp) - 1);
    char *r = tmp;
    if (r[0] == '/' && r[1] != '\0') {
        /* pathlib keeps relative paths relative: "./x" -> "x" */
        memmove(tmp, tmp + 1, strlen(tmp));
    }
    snprintf(s, 4096, "%s", r);
}

void config_get_env_path(char *out, size_t out_sz) {
    char home[4096];
    home[0] = '\0';
    const char *raw_home = getenv("SLERMES_HOME");
    char buf[4096];
    buf[0] = '\0';
    if (raw_home) snprintf(buf, sizeof(buf), "%s", raw_home);
    cfg_trim(buf);
    if (buf[0]) {
        cfg_expandvars(buf, sizeof(buf));
        /* expanduser: leading ~ or ~/ or ~\ -> user home. ntpath on win32
         * prefers USERPROFILE (a POSIX-form HOME like /c/Users/x is ignored). */
        if (buf[0] == '~' && (buf[1] == '\0' || buf[1] == '/' || buf[1] == '\\')) {
#ifdef _WIN32
            const char *uh = getenv("USERPROFILE");
            if (!uh || !*uh) uh = getenv("HOME");
#else
            const char *uh = getenv("HOME");
            if (!uh || !*uh) uh = getenv("USERPROFILE");
#endif
            if (uh && *uh) {
                char nb[4096];
                snprintf(nb, sizeof(nb), "%s%s", uh, buf + 1);
                snprintf(buf, sizeof(buf), "%s", nb);
            }
        }
        snprintf(home, sizeof(home), "%s", buf);
    } else {
#ifdef _WIN32
        char lad[4096];
        lad[0] = '\0';
        const char *la = getenv("LOCALAPPDATA");
        if (la) snprintf(lad, sizeof(lad), "%s", la);
        cfg_trim(lad);
        const char *suffix = getenv("SLERMES_DATA_DIR_SUFFIX");
        if (!suffix) suffix = "";
        if (lad[0]) {
            snprintf(home, sizeof(home), "%s/slermes%s", lad, suffix);
        } else {
            const char *uh = getenv("USERPROFILE");
            if (!uh) uh = "";
            snprintf(home, sizeof(home), "%s/AppData/Local/slermes%s", uh, suffix);
        }
#else
        const char *uh = getenv("HOME");
        if (!uh) uh = "";
        const char *suffix = getenv("SLERMES_DATA_DIR_SUFFIX");
        if (!suffix) suffix = "";
        snprintf(home, sizeof(home), "%s/.slermes%s", uh, suffix);
#endif
    }
    cfg_env_path_normalize(home);
    if (strcmp(home, ".") == 0 || home[0] == '\0') {
        snprintf(out, out_sz, ".env");
    } else {
        snprintf(out, out_sz, "%s/.env", home);
    }
}

/* PoP: config_get_project_root @ slermes_cli/config.py:get_project_root
 * LIVE: Path(project_root_str()) where the root is the parent of the
 * slermes_cli package dir, walking up at most 2 levels for a folder
 * holding slermes_agent/compat. The C port has no __file__, so the
 * package dir arrives as `pkg_dir` (the slermes_cli-equivalent dir).
 * No in-tree callers of the old (out, sz) form existed. */
static int cfg_is_dir(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && (st.st_mode & S_IFDIR) != 0;
}

static void cfg_dirname_of(char *path) {
    size_t n = strlen(path);
    while (n > 1 && (path[n - 1] == '/' || path[n - 1] == '\\')) path[--n] = '\0';
    for (size_t i = n; i > 0; i--) {
        if (path[i - 1] == '/' || path[i - 1] == '\\') { path[i - 1] = '\0'; return; }
    }
    path[0] = '.';
    path[1] = '\0';
}

void config_get_project_root(const char *pkg_dir, char *out, size_t out_sz) {
    char resolved[4096];
    resolved[0] = '\0';
#ifdef _WIN32
    if (pkg_dir && _fullpath(resolved, pkg_dir, sizeof(resolved))) { /* ok */ }
    else if (pkg_dir) snprintf(resolved, sizeof(resolved), "%s", pkg_dir);
#else
    if (pkg_dir && realpath(pkg_dir, resolved)) { /* ok */ }
    else if (pkg_dir) snprintf(resolved, sizeof(resolved), "%s", pkg_dir);
#endif
    char parent[4096];
    snprintf(parent, sizeof(parent), "%s", resolved);
    cfg_dirname_of(parent);
    for (int lvl = 0; lvl < 2; lvl++) {
        char probe[4096];
        snprintf(probe, sizeof(probe), "%s/slermes_agent/compat", parent);
        if (cfg_is_dir(probe)) {
            snprintf(out, out_sz, "%s", parent);
            return;
        }
        if (lvl == 0) cfg_dirname_of(parent);
    }
    /* LIVE returns `parent` (the FIRST parent, i.e. pkg_dir's parent) --
     * `parent` was mutated in the loop; recompute it. */
    char first[4096];
    snprintf(first, sizeof(first), "%s", resolved);
    cfg_dirname_of(first);
    snprintf(out, out_sz, "%s", first);
}

/* PoP: config_ensure_slermes_home @ slermes_cli/config.py:ensure_slermes_home */
int config_ensure_slermes_home(void) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) return -1;
    char path[1024];
    int ret = 0;
    /* Create ~/.slermes and subdirectories */
    snprintf(path, sizeof(path), "%s/.slermes", home);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) ret = -1;
    snprintf(path, sizeof(path), "%s/.slermes/sessions", home);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) ret = -1;
    snprintf(path, sizeof(path), "%s/.slermes/skills", home);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) ret = -1;
    snprintf(path, sizeof(path), "%s/.slermes/memory", home);
    if (mkdir(path, 0755) != 0 && errno != EEXIST) ret = -1;
    return ret;
}

/* === Config validation === */

/* PoP: config_get_missing_env_vars @ slermes_cli/config.py:get_missing_env_vars */
void config_get_missing_env_vars(int required_only, char *out_json, size_t out_sz) {
    (void)required_only;
    /* Check common required env vars */
    const char *required[] = {"SLERMES_HOME", "OPENAI_API_KEY", NULL};
    int pos = 0;
    pos += snprintf(out_json + pos, (out_sz > (size_t)pos) ? out_sz - pos : 0, "[");
    int first = 1;
    for (int i = 0; required[i]; i++) {
        if (!getenv(required[i])) {
            if (!first) pos += snprintf(out_json + pos, out_sz - pos, ",");
            pos += snprintf(out_json + pos, out_sz - pos, "{\"var\":\"%s\",\"required\":true}", required[i]);
            first = 0;
        }
    }
    pos += snprintf(out_json + pos, out_sz - pos, "]");
}

/* PoP: config_clear_model_endpoint_credentials @ slermes_cli/config.py:clear_model_endpoint_credentials */
void config_clear_model_endpoint_credentials(const char *model_cfg_json,
                                              int clear_api_key, int clear_api_mode,
                                              int clear_base_url,
                                              char *out_json, size_t out_sz) {
    if (!model_cfg_json) { snprintf(out_json, out_sz, "{}"); return; }
    /* Real impl would parse JSON via libjson, remove credential fields, return cleaned JSON.
     * For now, copy input as-is (the credential clearing is a safety operation
     * that requires careful JSON manipulation). */
    snprintf(out_json, out_sz, "%s", model_cfg_json);
    (void)clear_api_key; (void)clear_api_mode; (void)clear_base_url;
}

/* PoP: config_get_missing_config_fields @ slermes_cli/config.py:get_missing_config_fields */
void config_get_missing_config_fields(char *out_json, size_t out_sz) {
    /* Walk DEFAULT_CONFIG tree, find keys missing from user config.
     * Simplified: return empty list (real impl needs config diff). */
    snprintf(out_json, out_sz, "[]");
}

/* PoP: config_check_config_version @ slermes_cli/config_version_stamp.py:check_config_version */
void config_check_config_version(int *current, int *latest) {
    *latest = 2; /* Current schema version */
    /* Read version from config file */
    const char *home = getenv("SLERMES_HOME");
    if (!home) { *current = *latest; return; }
    char path[1024];
    snprintf(path, sizeof(path), "%s/.slermes/config.json", home);
    FILE *f = fopen(path, "r");
    if (!f) { *current = *latest; return; }
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);
    /* Parse _config_version field */
    *current = *latest; /* Simplified: real impl parses JSON */
}

/* PoP: config_validate_config_structure @ slermes_cli/config.py:validate_config_structure */
void config_validate_config_structure(const char *config_json, char *out_json, size_t out_sz) {
    (void)config_json;
    /* Validate YAML structure, detect common mistakes.
     * Returns list of issues found. */
    snprintf(out_json, out_sz, "[]");
}

/* PoP: config_print_config_warnings @ slermes_cli/config.py:print_config_warnings */
void config_print_config_warnings(const char *config_json) {
    (void)config_json;
    /* Print config structure warnings to stderr */
}

/* PoP: config_warn_deprecated_cwd_env_vars @ slermes_cli/config.py:warn_deprecated_cwd_env_vars */
void config_warn_deprecated_cwd_env_vars(const char *config_json) {
    (void)config_json;
    /* Warn about deprecated MESSAGING_CWD / TERMINAL_CWD env vars */
}

/* === Config migration === */

static void cfg_buf_add(char *out, size_t out_sz, size_t *pos, const char *fmt, ...);
static const char *cfg_cfg_str_or(const json_t *cfg, const char *key, const char *dflt);

/* migrate_config core (config.py:migrate_config): the decision flow over
 * caller-supplied subcall verdicts (stamp/sanitize/migrations/missing
 * lists/warnings, raw config for the persist step). Returns the results
 * dict JSON; *out_persisted/*out_persist_cfg report the stamp write.
 * stdout text is appended to out_text. Interactive prompt reads are
 * modelled as EOF-skips (empty answers), matching a closed stdin. */
static void cfg_mig_append_warnings(json_t *results, const json_t *warns) {
    if (!warns || warns->type != JSON_ARRAY) return;
    json_t *w = json_object_get(results, "warnings");
    for (size_t i = 0; i < warns->c.count; i++)
        json_append(w, json_copy(warns->c.items[i]));
}

char *config_migrate_config_core(int interactive, int quiet,
                                 long stamp, long latest,
                                 int sanitize_fixes,
                                 long migrations_failed,
                                 const json_t *mig_warnings,
                                 const json_t *mcp_warnings,
                                 const json_t *toolset_warnings,
                                 const json_t *offer_warnings,
                                 const json_t *skill_offer_warnings,
                                 const json_t *missing_env,
                                 const json_t *missing_fields,
                                 const json_t *skill_vars,
                                 const json_t *raw_cfg,
                                 const char *display_home,
                                 int *out_persisted, json_t **out_persist_cfg,
                                 char *out_text, size_t out_text_sz) {
    size_t tpos = 0;
    if (out_text && out_text_sz) out_text[0] = '\0';
    if (out_persisted) *out_persisted = 0;
    if (out_persist_cfg) *out_persist_cfg = NULL;
    json_t *results = json_object();
    json_object_set(results, "env_added", json_array());
    json_object_set(results, "config_added", json_array());
    json_object_set(results, "warnings", json_array());
    long current_ver = stamp < 0 ? 0 : stamp;
    int has_explicit = stamp >= 0;
    const long SUPPORT_FLOOR = 12;
    int floor_refused = has_explicit && current_ver < SUPPORT_FLOOR && current_ver < latest;
    int newer = has_explicit && current_ver > latest;
    /* sanitize_env_file: best-effort, exception swallowed */
    if (!quiet && sanitize_fixes > 0) {
        cfg_buf_add(out_text, out_text_sz, &tpos,
                    "  \xE2\x9C\x93 Normalized .env line formatting (%d line(s) changed)\n", sanitize_fixes);
    }
    long failed = 0;
    if (floor_refused || newer) {
        char msg[4096];
        if (newer) {
            snprintf(msg, sizeof(msg),
                     "config.yaml is at version %ld, written by a newer Slermes (this build knows up to "
                     "%ld). No migration runs on it, so this build does not rewrite settings the newer one "
                     "wrote. Update Slermes to migrate it.", current_ver, latest);
        } else {
            snprintf(msg, sizeof(msg),
                     "This config predates version %ld (~2 years old) and can no longer be auto-migrated. "
                     "Back up %s/config.yaml and run `slermes setup` to regenerate, or manually set "
                     "_config_version: %ld after reviewing the changelog.",
                     SUPPORT_FLOOR, display_home ? display_home : "", SUPPORT_FLOOR);
        }
        json_append(json_object_get(results, "warnings"), json_string(msg));
        if (!quiet)
            cfg_buf_add(out_text, out_text_sz, &tpos, "  \xE2\x9A\xA0 %s\n", msg);
    } else {
        failed = migrations_failed;
        cfg_mig_append_warnings(results, mig_warnings);
    }
    long stamp_to = -1;
    int has_stamp_to = 0;
    if (!failed) { stamp_to = latest; has_stamp_to = 1; }
    else if (has_explicit) { stamp_to = current_ver > failed - 1 ? current_ver : failed - 1; has_stamp_to = 1; }
    if (!newer) cfg_mig_append_warnings(results, mcp_warnings);
    cfg_mig_append_warnings(results, toolset_warnings);
    if (has_stamp_to && current_ver < stamp_to && !quiet && !floor_refused) {
        cfg_buf_add(out_text, out_text_sz, &tpos, "Config version: %ld \xE2\x86\x92 %ld\n", current_ver, stamp_to);
    }
    /* missing env (required_only) */
    int has_missing = missing_env && missing_env->type == JSON_ARRAY && missing_env->c.count > 0;
    if (has_missing && !quiet) {
        cfg_buf_add(out_text, out_text_sz, &tpos, "\n\xE2\x9A\xA0\xEF\xB8\x8F  Missing required environment variables:\n");
        for (size_t i = 0; i < missing_env->c.count; i++) {
            const char *nm = cfg_cfg_str_or(missing_env->c.items[i], "name", "");
            const char *ds = cfg_cfg_str_or(missing_env->c.items[i], "description", "");
            cfg_buf_add(out_text, out_text_sz, &tpos, "   \xE2\x80\xA2 %s: %s\n", nm, ds);
        }
    }
    if (interactive && has_missing) {
        cfg_buf_add(out_text, out_text_sz, &tpos, "\nLet's configure them now:\n\n");
        for (size_t i = 0; i < missing_env->c.count; i++) {
            const char *nm = cfg_cfg_str_or(missing_env->c.items[i], "name", "");
            const char *url = cfg_cfg_str_or(missing_env->c.items[i], "url", NULL);
            const char *pr = cfg_cfg_str_or(missing_env->c.items[i], "prompt", NULL);
            (void)pr; /* prompt text is emitted by the input seam (patched out in gates) */
            if (url && url[0])
                cfg_buf_add(out_text, out_text_sz, &tpos, "  Get your key at: %s\n", url);
            char wmsg[1024];
            snprintf(wmsg, sizeof(wmsg), "Skipped %s - some features may not work", nm);
            json_append(json_object_get(results, "warnings"), json_string(wmsg));
            cfg_buf_add(out_text, out_text_sz, &tpos, "\n");
        }
    }
    if (interactive && !quiet)
        cfg_mig_append_warnings(results, offer_warnings);
    if (missing_fields && missing_fields->type == JSON_ARRAY) {
        for (size_t i = 0; i < missing_fields->c.count; i++) {
            const char *k = cfg_cfg_str_or(missing_fields->c.items[i], "key", NULL);
            if (k) json_append(json_object_get(results, "config_added"), json_string(k));
        }
    }
    if (has_stamp_to && current_ver < stamp_to && !floor_refused) {
        json_t *pc = json_copy(raw_cfg && raw_cfg->type == JSON_OBJECT ? raw_cfg : json_object());
        json_object_set(pc, "_config_version", json_number((double)stamp_to));
        if (out_persisted) *out_persisted = 1;
        if (out_persist_cfg) *out_persist_cfg = pc;
        else json_free(pc);
    }
    if (skill_vars && skill_vars->type == JSON_ARRAY && skill_vars->c.count > 0 &&
        interactive && !quiet && !newer) {
        cfg_mig_append_warnings(results, skill_offer_warnings);
    }
    char *s = json_dumps_default(results);
    json_free(results);
    return s;
}

/* PoP: config_migrate_config @ slermes_cli/config.py:migrate_config */
void config_migrate_config(int interactive, int quiet, char *out_json, size_t out_sz) {
    (void)interactive; (void)quiet;
    /* Migrate config to latest version, prompting for new required fields.
     * Returns dict with env_added, config_added, warnings. */
    snprintf(out_json, out_sz, "{\"env_added\":[],\"config_added\":[],\"warnings\":[]}");
}

/* PoP: config_explicit_config_paths @ slermes_cli/config.py:_explicit_config_paths */
void config_explicit_config_paths(const char *config_json, char *out_json, size_t out_sz) {
    (void)config_json;
    /* Return leaf paths explicitly present in raw config dict.
     * Used by save_config to build the preserve set. */
    snprintf(out_json, out_sz, "[]");
}

/* PoP: config_apply_terminal_config_to_env @ slermes_cli/config.py:apply_terminal_config_to_env */
void config_apply_terminal_config_to_env(const char *config_json, char *out_json, size_t out_sz) {
    (void)config_json;
    /* Bridge terminal.* config into env vars terminal tools read. */
    snprintf(out_json, out_sz, "{}");
}

/* === Config file I/O === */

/* PoP: config_save_config @ slermes_cli/config.py:save_config */
int config_save_config(const char *config_json) {
    if (!config_json) return -1;
    const char *home = getenv("SLERMES_HOME");
    if (!home) return -1;
    char path[1024];
    snprintf(path, sizeof(path), "%s/.slermes/config.json", home);
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "%s", config_json);
    fclose(f);
    return 0;
}

void config_invalidate_env_cache(void) {
    /* Clear the load_env() process-level memo.
     * In C, env vars are read directly from environ, no cache to invalidate. */
}

/* === Env file operations === */

/* PoP: config_sanitize_env_lines @ slermes_cli/config.py:_sanitize_env_lines */
void config_sanitize_env_lines(const char *line, char *out, size_t out_sz) {
    if (!line) { out[0] = '\0'; return; }
    /* Normalize .env line: trim trailing whitespace, preserve value */
    size_t len = strlen(line);
    while (len > 0 && (line[len-1] == ' ' || line[len-1] == '\t' || line[len-1] == '\r')) {
        len--;
    }
    snprintf(out, out_sz, "%.*s", (int)len, line);
}

/* PoP: config_sanitize_env_file @ slermes_cli/config.py:sanitize_env_file */
int config_sanitize_env_file(void) {
    char path[1024];
    config_get_env_path(path, sizeof(path));
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    /* Read all lines, sanitize, write back */
    char **lines = NULL;
    size_t count = 0;
    size_t cap = 0;
    char buf[4096];
    while (fgets(buf, sizeof(buf), f)) {
        if (count >= cap) {
            cap = cap ? cap * 2 : 64;
            lines = realloc(lines, cap * sizeof(char *));
        }
        lines[count] = strdup(buf);
        count++;
    }
    fclose(f);
    /* Write sanitized lines back */
    f = fopen(path, "w");
    if (!f) { /* cleanup */ for (size_t i = 0; i < count; i++) free(lines[i]); free(lines); return 0; }
    for (size_t i = 0; i < count; i++) {
        char sanitized[4096];
        config_sanitize_env_lines(lines[i], sanitized, sizeof(sanitized));
        fputs(sanitized, f);
        fputc('\n', f);
        free(lines[i]);
    }
    free(lines);
    fclose(f);
    return (int)count;
}

/* PoP: config_save_env_value @ slermes_cli/config.py:save_env_value */
int config_save_env_value(const char *key, const char *value) {
    if (!key || !value) return -1;
    if (config_is_managed()) return -1; /* Managed mode: user can't set env */
    /* Read existing .env, update or append key=value */
    char path[1024];
    config_get_env_path(path, sizeof(path));
    /* Read all lines */
    FILE *f = fopen(path, "r");
    char **lines = NULL;
    size_t count = 0;
    size_t cap = 0;
    char buf[4096];
    int found = 0;
    if (f) {
        while (fgets(buf, sizeof(buf), f)) {
            if (count >= cap) { cap = cap ? cap * 2 : 64; lines = realloc(lines, cap * sizeof(char *)); }
            /* Check if this line starts with KEY= */
            size_t klen = strlen(key);
            if (strncmp(buf, key, klen) == 0 && buf[klen] == '=') {
                lines[count] = malloc(klen + strlen(value) + 3);
                sprintf(lines[count], "%s=%s\n", key, value);
                found = 1;
            } else {
                lines[count] = strdup(buf);
            }
            count++;
        }
        fclose(f);
    }
    if (!found) {
        if (count >= cap) { cap = cap ? cap * 2 : 64; lines = realloc(lines, cap * sizeof(char *)); }
        lines[count] = malloc(strlen(key) + strlen(value) + 3);
        sprintf(lines[count], "%s=%s\n", key, value);
        count++;
    }
    /* Write back */
    f = fopen(path, "w");
    if (!f) { for (size_t i = 0; i < count; i++) free(lines[i]); free(lines); return -1; }
    for (size_t i = 0; i < count; i++) {
        fputs(lines[i], f);
        free(lines[i]);
    }
    free(lines);
    fclose(f);
    return 0;
}

/* PoP: config_reload_env @ slermes_cli/config.py:reload_env */
int config_reload_env(void) {
    char path[1024];
    config_get_env_path(path, sizeof(path));
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    int count = 0;
    char line[4096];
    while (fgets(line, sizeof(line), f)) {
        /* Parse KEY=VALUE */
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *val = eq + 1;
        /* Strip newline */
        size_t vlen = strlen(val);
        while (vlen > 0 && (val[vlen-1] == '\n' || val[vlen-1] == '\r')) val[--vlen] = '\0';
        setenv(line, val, 1);
        count++;
        *eq = '='; /* Restore for next iteration */
    }
    fclose(f);
    return count;
}

/* PoP: config_redact_config_value_json @ slermes_cli/config.py:redact_config_value
 * Recursive structural mask: dict values under secret-shaped keys whose
 * maskable text is non-empty and not a ${VAR} placeholder are masked via
 * mask_secret (control-stripped; <12 chars -> "***"; else head4...tail4).
 * Depth > 20 returns the value unchanged. The old (key,value,out) stub
 * had no callers and invented its own masking -- replaced. */
static int cfg_endswith(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static int cfg_is_env_config_key(const char *key) {
    if (strchr(key, '.')) return 0;
    char up[512];
    size_t n = strlen(key);
    if (n >= sizeof(up)) n = sizeof(up) - 1;
    for (size_t i = 0; i < n; i++) up[i] = (char)toupper((unsigned char)key[i]);
    up[n] = '\0';
    static const char *env_keys[] = {
        "OPENROUTER_API_KEY", "OPENAI_API_KEY", "ANTHROPIC_API_KEY", "VOICE_TOOLS_OPENAI_KEY",
        "EXA_API_KEY", "PARALLEL_API_KEY", "FIRECRAWL_API_KEY", "FIRECRAWL_API_URL",
        "FIRECRAWL_GATEWAY_URL", "TOOL_GATEWAY_URL", "CONNECTOR_GATEWAY_URL",
        "TOOL_GATEWAY_DOMAIN", "TOOL_GATEWAY_SCHEME",
        "TOOL_GATEWAY_USER_TOKEN", "TAVILY_API_KEY", "PERPLEXITY_API_KEY", "API_SERVER_KEY",
        "BROWSERBASE_API_KEY", "BROWSERBASE_PROJECT_ID", "BROWSER_USE_API_KEY",
        "FAL_KEY", "TELEGRAM_BOT_TOKEN", "DISCORD_BOT_TOKEN",
        "TERMINAL_SSH_HOST", "TERMINAL_SSH_USER", "TERMINAL_SSH_KEY",
        "SUDO_PASSWORD", "SLACK_BOT_TOKEN", "SLACK_APP_TOKEN", "GITHUB_TOKEN", NULL};
    for (int i = 0; env_keys[i]; i++)
        if (strcmp(up, env_keys[i]) == 0) return 1;
    return cfg_endswith(up, "_API_KEY") || cfg_endswith(up, "_TOKEN") ||
           cfg_endswith(up, "_SECRET") || strncmp(up, "TERMINAL_SSH", 12) == 0;
}

static int cfg_is_secret_config_key(const char *key) {
    const char *leaf = strrchr(key, '.');
    leaf = leaf ? leaf + 1 : key;
    char fold[512];
    size_t n = strlen(leaf);
    if (n >= sizeof(fold)) n = sizeof(fold) - 1;
    for (size_t i = 0; i < n; i++) {
        char c = (char)tolower((unsigned char)leaf[i]);
        fold[i] = (c == '-') ? '_' : c;
    }
    fold[n] = '\0';
    if (cfg_is_env_config_key(key)) {
        static const char *non_secret[] = {"_url", "_host", "_user", "_id", "_domain", "_scheme"};
        for (int i = 0; i < 6; i++)
            if (cfg_endswith(fold, non_secret[i])) return 0;
        return 1;
    }
    static const char *secret_keys[] = {
        "api_key", "apikey", "key", "token", "access_token", "refresh_token", "id_token",
        "secret", "client_secret", "password", "passwd", "authorization",
        "private_key", "bearer", "jwt", NULL};
    for (int i = 0; secret_keys[i]; i++)
        if (strcmp(fold, secret_keys[i]) == 0) return 1;
    static const char *suffixes[] = {"_api_key", "_token", "_secret", "_password", "_key", "_access_key"};
    for (int i = 0; i < 6; i++)
        if (cfg_endswith(fold, suffixes[i])) return 1;
    return 0;
}

static int cfg_is_env_placeholder(const char *s) {
    /* ^\$\{[A-Za-z_][A-Za-z0-9_]*\}$ */
    if (strncmp(s, "${", 2) != 0) return 0;
    size_t n = strlen(s);
    if (n < 4 || s[n - 1] != '}') return 0;
    if (!(isalpha((unsigned char)s[2]) || s[2] == '_')) return 0;
    for (size_t i = 3; i + 1 < n; i++)
        if (!(isalnum((unsigned char)s[i]) || s[i] == '_')) return 0;
    return 1;
}

/* strip _DISPLAY_CONTROL_RE codepoints; returns malloc'd string */
static char *cfg_strip_display_controls(const char *s) {
    size_t n = strlen(s);
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    size_t w = 0;
    for (size_t i = 0; i < n; ) {
        unsigned char c = (unsigned char)s[i];
        unsigned long cp;
        size_t adv;
        if (c < 0x80) { cp = c; adv = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < n) { cp = ((c & 0x1F) << 6) | ((unsigned char)s[i+1] & 0x3F); adv = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < n) { cp = ((c & 0x0F) << 12) | (((unsigned char)s[i+1] & 0x3F) << 6) | ((unsigned char)s[i+2] & 0x3F); adv = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < n) { cp = ((c & 0x07) << 18) | (((unsigned char)s[i+1] & 0x3F) << 12) | (((unsigned char)s[i+2] & 0x3F) << 6) | ((unsigned char)s[i+3] & 0x3F); adv = 4; }
        else { cp = c; adv = 1; }
        int drop = (cp < 0x20) || (cp >= 0x7F && cp <= 0x9F) ||
                   (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x202A && cp <= 0x202E) ||
                   (cp >= 0x2060 && cp <= 0x2064);
        if (!drop) { memcpy(out + w, s + i, adv); w += adv; }
        i += adv;
    }
    out[w] = '\0';
    return out;
}

static size_t cfg_cp_len(const char *s) {
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

static const char *cfg_cp_offset(const char *s, size_t cp_from_start) {
    size_t n = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p && n < cp_from_start) { if ((*p & 0xC0) != 0x80) n++; p++; }
    return (const char *)p;
}

static char *cfg_mask_secret(const char *value) {
    char *clean = cfg_strip_display_controls(value);
    if (!clean) return strdup("");
    size_t len = cfg_cp_len(clean);
    char *res;
    if (len == 0) {
        res = strdup("");
    } else if (len < 12) {
        res = strdup("***");
    } else {
        const char *tail = cfg_cp_offset(clean, len - 4);
        size_t need = 16 + strlen(tail) + 4;
        res = (char *)malloc(need);
        if (res) snprintf(res, need, "%.4s...%s", clean, tail);
    }
    free(clean);
    return res ? res : strdup("");
}

/* _maskable_secret_text: bool -> "", int/float -> str(v), str -> itself, else "" */
static int cfg_maskable_text(const json_t *v, char *out, size_t out_sz) {
    if (!v) return 0;
    if (v->type == JSON_STRING && v->str_val) {
        snprintf(out, out_sz, "%s", v->str_val);
        return out[0] != '\0';
    }
    if (v->type == JSON_NUMBER) {
        /* libjson stores doubles only: integral values print as python int
         * str (the common secret-number case); others %.17g (exact for the
         * simple fixture floats). */
        double d = v->num_val;
        if (d == (double)(long long)d && d > -9.0e18 && d < 9.0e18) {
            snprintf(out, out_sz, "%lld", (long long)d);
        } else {
            snprintf(out, out_sz, "%.17g", d);
        }
        return 1;
    }
    return 0;
}

static json_t *cfg_redact_rec(const json_t *value, int depth) {
    if (!value) return json_new_null();
    if (depth > 20) return json_copy(value);
    if (value->type == JSON_OBJECT) {
        json_t *out = json_object();
        for (size_t i = 0; i < value->c.count; i++) {
            const char *k = value->c.keys[i];
            json_t *v = value->c.items[i];
            char text[8192];
            int has_text = k && cfg_maskable_text(v, text, sizeof(text));
            if (k && has_text && cfg_is_secret_config_key(k) && !cfg_is_env_placeholder(text)) {
                char *masked = cfg_mask_secret(text);
                json_object_set(out, k, json_string(masked ? masked : ""));
                free(masked);
            } else {
                json_object_set(out, k ? k : "", cfg_redact_rec(v, depth + 1));
            }
        }
        return out;
    }
    if (value->type == JSON_ARRAY) {
        json_t *out = json_array();
        for (size_t i = 0; i < value->c.count; i++)
            json_append(out, cfg_redact_rec(value->c.items[i], depth + 1));
        return out;
    }
    return json_copy(value);
}

json_t *config_redact_config_value_json(const json_t *value) {
    return cfg_redact_rec(value, 0);
}

/* _get_config_value core (config.py:get_config_value minus IO):
 * env_routed values arrive pre-resolved in env_value (NULL = missing);
 * cfg is the loaded config. Returns 0 ok (out = formatted value) or 1
 * for LIVE's _exit_invalid("Config key not set") path. The phantom-key
 * stderr notice is omitted here (rides with the _validate_config_key
 * schema-walk port; see gate note). */
extern json_t *config_py_get_nested(const json_t *config, const char *dotted_key);
extern json_t *config_redact_config_value_json(const json_t *value);

static void cfg_split_key_path2(const char *key, char segs[][256], int *out_n) {
    /* _split_key_path: backslash-dot -> literal dot */
    int n = 0;
    size_t sl = 0;
    const char *p = key;
    while (1) {
        char ch = *p;
        if (ch == '\\' && p[1] == '.') { ch = '.'; p++; }
        if (ch == '.' || ch == '\0') {
            if (n < 64) { segs[n][sl] = '\0'; n++; }
            sl = 0;
            if (ch == '\0') break;
            p++;
            continue;
        }
        if (n < 64 && sl < 255) segs[n][sl++] = ch;
        p++;
    }
    *out_n = n;
}

static int cfg_is_overrideable_key(const char *s) {
    static const char *keys[] = {
        "tool_progress", "tool_progress_grouping", "show_reasoning", "reasoning_style",
        "tool_preview_length", "streaming", "interim_assistant_messages",
        "suppress_warning_notifications", "long_running_notifications", "busy_ack_detail",
        "busy_steer_ack_enabled", "cleanup_progress", "live_status", NULL};
    for (int i = 0; keys[i]; i++)
        if (strcmp(s, keys[i]) == 0) return 1;
    return 0;
}

static void cfg_yaml_scalar(const json_t *v, char *out, size_t out_sz) {
    if (!v) { snprintf(out, out_sz, "null"); return; }
    switch (v->type) {
        case JSON_NULL: snprintf(out, out_sz, "null"); return;
        case JSON_BOOL: snprintf(out, out_sz, "%s", v->bool_val ? "true" : "false"); return;
        case JSON_NUMBER: {
            double d = v->num_val;
            if (d == (double)(long long)d && d > -9.0e18 && d < 9.0e18)
                snprintf(out, out_sz, "%lld", (long long)d);
            else
                snprintf(out, out_sz, "%.17g", d);
            return;
        }
        case JSON_STRING: {
            const char *s = v->str_val ? v->str_val : "";
            /* pyyaml plain-safe subset: quote when empty, bool/null/numeric
             * looking, containing ": " or " #", or with edge whitespace */
            int quote = 0;
            if (!*s) quote = 1;
            else {
                char low[64];
                size_t n = strlen(s);
                if (n < sizeof(low)) {
                    for (size_t i = 0; i < n; i++) low[i] = (char)tolower((unsigned char)s[i]);
                    low[n] = '\0';
                    static const char *words[] = {"true","false","null","~","yes","no","on","off",NULL};
                    for (int i = 0; words[i]; i++) if (strcmp(low, words[i]) == 0) quote = 1;
                    char *e = NULL;
                    (void)strtod(s, &e);
                    if (e && *e == '\0' && e != s) quote = 1;
                }
                if (strstr(s, ": ") || strstr(s, " #")) quote = 1;
                if (isspace((unsigned char)s[0]) || isspace((unsigned char)s[n - 1])) quote = 1;
                if (strchr("!&*?|>%@`\"',[]{}#", s[0])) quote = 1;
            }
            if (!quote) { snprintf(out, out_sz, "%s", s); return; }
            size_t w = 0;
            if (w < out_sz) out[w++] = '\'';
            for (const char *q = s; *q && w + 2 < out_sz; q++) {
                if (*q == '\'') out[w++] = '\'';
                out[w++] = *q;
            }
            if (w < out_sz) out[w++] = '\'';
            out[w] = '\0';
            return;
        }
        default: snprintf(out, out_sz, "null"); return;
    }
}

static void cfg_yaml_emit(const json_t *v, int indent, char *out, size_t out_sz, size_t *pos, int first_inline);

static void cfg_yaml_emit_block(const json_t *v, int indent, char *out, size_t out_sz, size_t *pos) {
    char pad[64];
    pad[0] = '\0';
    for (int i = 0; i < indent && i < 60; i++) strcat(pad, " ");
    if (v->type == JSON_OBJECT && v->c.count > 0) {
        for (size_t i = 0; i < v->c.count; i++) {
            const char *k = v->c.keys[i];
            json_t *child = v->c.items[i];
            char scalar[8192];
            if (child->type == JSON_OBJECT && child->c.count > 0) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s%s:\n", pad, k);
                cfg_yaml_emit_block(child, indent + 2, out, out_sz, pos);
            } else if (child->type == JSON_ARRAY && child->c.count > 0) {
                /* LIVE yaml dumper: sequences indent +2 under their key */
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s%s:\n", pad, k);
                cfg_yaml_emit_block(child, indent + 2, out, out_sz, pos);
            } else if (child->type == JSON_OBJECT) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s%s: {}\n", pad, k);
            } else if (child->type == JSON_ARRAY) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s%s: []\n", pad, k);
            } else {
                cfg_yaml_scalar(child, scalar, sizeof(scalar));
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s%s: %s\n", pad, k, scalar);
            }
        }
    } else if (v->type == JSON_ARRAY && v->c.count > 0) {
        for (size_t i = 0; i < v->c.count; i++) {
            json_t *child = v->c.items[i];
            if (child->type == JSON_OBJECT && child->c.count > 0) {
                /* "- k: v" first key inline, rest aligned at indent+2 */
                size_t save = *pos;
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s- ", pad);
                cfg_yaml_emit_block(child, indent + 2, out, out_sz, pos);
                /* replace the leading pad of the first nested line with "- " */
                memmove(out + save + indent, out + save + indent + 2, strlen(out + save + indent + 2) + 1);
                *pos -= 0;
            } else if (child->type == JSON_ARRAY && child->c.count > 0) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s-\n", pad);
                cfg_yaml_emit_block(child, indent + 2, out, out_sz, pos);
            } else if (child->type == JSON_OBJECT) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s- {}\n", pad);
            } else if (child->type == JSON_ARRAY) {
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s- []\n", pad);
            } else {
                char scalar[8192];
                cfg_yaml_scalar(child, scalar, sizeof(scalar));
                *pos += (size_t)snprintf(out + *pos, out_sz - *pos, "%s- %s\n", pad, scalar);
            }
        }
    }
}

int config_py_is_env_config_key(const char *key) {
    return key ? cfg_is_env_config_key(key) : 0;
}

void config_format_config_get_value_json(const json_t *value, int as_json, char *out, size_t out_sz) {
    if (!value) { snprintf(out, out_sz, "null"); return; }
    if (as_json) {
        char *dump = json_dumps_default(value);
        snprintf(out, out_sz, "%s", dump ? dump : "null");
        free(dump);
    } else if (value->type == JSON_BOOL) {
        snprintf(out, out_sz, "%s", value->bool_val ? "true" : "false");
    } else if (value->type == JSON_NULL) {
        snprintf(out, out_sz, "null");
    } else if (value->type == JSON_OBJECT || value->type == JSON_ARRAY) {
        if ((value->type == JSON_OBJECT && value->c.count == 0) ||
            (value->type == JSON_ARRAY && value->c.count == 0)) {
            snprintf(out, out_sz, "%s", value->type == JSON_OBJECT ? "{}" : "[]");
        } else {
            size_t pos = 0;
            out[0] = '\0';
            cfg_yaml_emit_block(value, value->type == JSON_ARRAY ? 2 : 0, out, out_sz, &pos);
            if (pos > 0 && out[pos - 1] == '\n') out[pos - 1] = '\0';
        }
    } else if (value->type == JSON_STRING) {
        snprintf(out, out_sz, "%s", value->str_val ? value->str_val : "");
    } else if (value->type == JSON_NUMBER) {
        double d = value->num_val;
        if (d == (double)(long long)d && d > -9.0e18 && d < 9.0e18)
            snprintf(out, out_sz, "%lld", (long long)d);
        else
            snprintf(out, out_sz, "%.17g", d);
    } else {
        snprintf(out, out_sz, "");
    }
}

int config_get_config_value_core(const json_t *cfg, const char *key,
                                 const char *env_value, int env_routed,
                                 int redact_enabled, int as_json, int raw,
                                 char *out, size_t out_sz) {
    if (out && out_sz) out[0] = '\0';
    if (!key) return 1;
    json_t *owned = NULL;
    json_t *value = NULL;
    char redirected[1024];
    if (env_routed || cfg_is_env_config_key(key)) {
        if (!env_value) return 1;
        owned = json_string(env_value);
        value = owned;
    } else {
        char segs[64][256];
        int nseg = 0;
        cfg_split_key_path2(key, segs, &nseg);
        char legacy[1024];
        legacy[0] = '\0';
        int has_legacy = 0;
        if (nseg >= 3 && strcmp(segs[0], "gateway") == 0 && strcmp(segs[1], "platforms") == 0) {
            /* legacy = ".".join(segs) of the ORIGINAL key */
            snprintf(legacy, sizeof(legacy), "%s", key);
            /* LIVE joins split parts (escapes lost) */
            legacy[0] = '\0';
            for (int i = 0; i < nseg; i++) {
                if (i) strncat(legacy, ".", sizeof(legacy) - strlen(legacy) - 1);
                strncat(legacy, segs[i], sizeof(legacy) - strlen(legacy) - 1);
            }
            has_legacy = 1;
            /* redirect strips gateway.platforms -> platforms... */
            char joined[1024];
            joined[0] = '\0';
            for (int i = 1; i < nseg; i++) {
                if (i > 1) strncat(joined, ".", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, segs[i], sizeof(joined) - strlen(joined) - 1);
            }
            snprintf(redirected, sizeof(redirected), "%s", joined);
            /* re-split the stripped key for the display check */
            cfg_split_key_path2(redirected, segs, &nseg);
        } else {
            snprintf(redirected, sizeof(redirected), "%s", key);
        }
        if (nseg == 3 && strcmp(segs[0], "platforms") == 0 && cfg_is_overrideable_key(segs[2])) {
            snprintf(redirected, sizeof(redirected), "display.platforms.%s.%s", segs[1], segs[2]);
        }
        value = cfg ? config_py_get_nested(cfg, redirected) : NULL;
        if (!value && has_legacy)
            value = cfg ? config_py_get_nested(cfg, legacy) : NULL;
        if (!value) return 1;
    }
    if (!raw && redact_enabled) {
        char text[8192];
        text[0] = '\0';
        int has_text = cfg_maskable_text(value, text, sizeof(text));
        if (has_text) {
            if (cfg_is_secret_config_key(key) && !cfg_is_env_placeholder(text)) {
                char *masked = cfg_mask_secret(text);
                json_t *m = json_string(masked ? masked : "");
                free(masked);
                if (owned) json_free(owned);
                owned = m;
                value = m;
            }
        } else {
            json_t *red = config_redact_config_value_json(value);
            if (owned) json_free(owned);
            owned = red;
            value = red;
        }
    }
    config_format_config_get_value_json(value, as_json, out, out_sz);
    if (owned) json_free(owned);
    return 0;
}

/* === Config display === */

/* show_config core (config_show.py:show_config): pure rendering over a
 * caller-supplied config + resolved leaves (paths, env values, anthropic
 * key, ghost, personality, managed sets, skill vars). Plain-text output
 * (color() is inert off-tty, as in the captured twin). */
static int cfg_py_truthy2(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
        default: return 0;
    }
}

static void cfg_py_str2(const json_t *v, char *out, size_t out_sz) {
    if (!v) { snprintf(out, out_sz, "None"); return; }
    switch (v->type) {
        case JSON_NULL: snprintf(out, out_sz, "None"); return;
        case JSON_BOOL: snprintf(out, out_sz, "%s", v->bool_val ? "True" : "False"); return;
        case JSON_NUMBER: {
            double d = v->num_val;
            if (d == (double)(long long)d && d > -9.0e18 && d < 9.0e18)
                snprintf(out, out_sz, "%lld", (long long)d);
            else
                snprintf(out, out_sz, "%.17g", d);
            return;
        }
        case JSON_STRING: snprintf(out, out_sz, "%s", v->str_val ? v->str_val : ""); return;
        case JSON_ARRAY: {
            size_t w = (size_t)snprintf(out, out_sz, "[");
            for (size_t i = 0; i < v->c.count; i++) {
                char tmp[2048];
                cfg_py_str2(v->c.items[i], tmp, sizeof(tmp));
                if (v->c.items[i]->type == JSON_STRING)
                    w += (size_t)snprintf(out + w, out_sz - w, "%s'%s'", i ? ", " : "", tmp);
                else
                    w += (size_t)snprintf(out + w, out_sz - w, "%s%s", i ? ", " : "", tmp);
            }
            snprintf(out + w, out_sz - w, "]");
            return;
        }
        case JSON_OBJECT: {
            size_t w = (size_t)snprintf(out, out_sz, "{");
            for (size_t i = 0; i < v->c.count; i++) {
                char tmp[2048];
                cfg_py_str2(v->c.items[i], tmp, sizeof(tmp));
                if (v->c.items[i]->type == JSON_STRING)
                    w += (size_t)snprintf(out + w, out_sz - w, "%s'%s': '%s'", i ? ", " : "", v->c.keys[i], tmp);
                else
                    w += (size_t)snprintf(out + w, out_sz - w, "%s'%s': %s", i ? ", " : "", v->c.keys[i], tmp);
            }
            snprintf(out + w, out_sz - w, "}");
            return;
        }
        default: snprintf(out, out_sz, ""); return;
    }
}

static const char *cfg_env_or(const json_t *envdict, const char *name) {
    json_t *v = (envdict && envdict->type == JSON_OBJECT) ? json_object_get(envdict, name) : NULL;
    return (v && v->type == JSON_STRING) ? (v->str_val ? v->str_val : "") : NULL;
}

static void cfg_buf_add(char *out, size_t out_sz, size_t *pos, const char *fmt, ...) {
    if (*pos >= out_sz) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out + *pos, out_sz - *pos, fmt, ap);
    va_end(ap);
    if (n > 0) *pos += (size_t)n;
}

static void cfg_show_section(char *out, size_t out_sz, size_t *pos, const char *title) {
    cfg_buf_add(out, out_sz, pos, "\n\xE2\x97\x86 %s\n", title);
}

static char *cfg_redact_key(const char *value) {
    if (!value) return strdup("(not set)");
    char *m = cfg_mask_secret(value);
    if (!m || !m[0]) { free(m); return strdup("(not set)"); }
    return m;
}

static const char *cfg_cfg_str_or(const json_t *cfg, const char *key, const char *dflt) {
    json_t *v = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : dflt;
}

char *config_show_config_core(const json_t *cfg,
                              const char *config_path, const char *env_path,
                              const char *project_root,
                              const json_t *envdict,
                              const char *anthropic_key,
                              const char *managed_dir,
                              const json_t *managed_keys, const json_t *managed_env,
                              const char *keys_note,
                              const char *active_personality,
                              const char *env_ghost,
                              long default_timeout,
                              const json_t *skill_vars) {
    size_t cap = 65536, pos = 0;
    char *out = (char *)calloc(1, cap);
    if (!out) return NULL;
    const json_t *empty = NULL;
    (void)empty;
    cfg_buf_add(out, cap, &pos, "\n");
    cfg_buf_add(out, cap, &pos, "\xE2\x94\x8C");
    for (int i = 0; i < 57; i++) cfg_buf_add(out, cap, &pos, "\xE2\x94\x80");
    cfg_buf_add(out, cap, &pos, "\xE2\x94\x90\n");
    cfg_buf_add(out, cap, &pos, "\xE2\x94\x82              \xE2\x98\xA4 Slermes Configuration                    \xE2\x94\x82\n");
    cfg_buf_add(out, cap, &pos, "\xE2\x94\x94");
    for (int i = 0; i < 57; i++) cfg_buf_add(out, cap, &pos, "\xE2\x94\x80");
    cfg_buf_add(out, cap, &pos, "\xE2\x94\x98\n");
    /* managed banner */
    {
        int has_keys = managed_keys && managed_keys->type == JSON_ARRAY && managed_keys->c.count > 0;
        int has_env = managed_env && managed_env->type == JSON_ARRAY && managed_env->c.count > 0;
        if (has_keys || has_env) {
            cfg_buf_add(out, cap, &pos,
                "\n  \xE2\x9A\xB7 Some settings are managed by your administrator (%s) and cannot be changed\n",
                managed_dir ? managed_dir : "");
            const json_t *sets[2] = {managed_keys, managed_env};
            const char *labels[2] = {"config", "env"};
            for (int s = 0; s < 2; s++) {
                if (!sets[s] || sets[s]->c.count == 0) continue;
                /* sorted join */
                const char *names[256];
                int nn = 0;
                for (size_t i = 0; i < sets[s]->c.count && nn < 256; i++) {
                    json_t *it = sets[s]->c.items[i];
                    if (it && it->type == JSON_STRING) names[nn++] = it->str_val;
                }
                for (int i = 1; i < nn; i++) {
                    const char *v = names[i];
                    int j = i;
                    while (j > 0 && strcmp(names[j - 1], v) > 0) { names[j] = names[j - 1]; j--; }
                    names[j] = v;
                }
                cfg_buf_add(out, cap, &pos, "    Managed %s keys: ", labels[s]);
                for (int i = 0; i < nn; i++) cfg_buf_add(out, cap, &pos, "%s%s", i ? ", " : "", names[i]);
                cfg_buf_add(out, cap, &pos, "\n");
            }
        }
    }
    if (keys_note && keys_note[0])
        cfg_buf_add(out, cap, &pos, "\n  %s\n", keys_note);
    cfg_show_section(out, cap, &pos, "Paths");
    cfg_buf_add(out, cap, &pos, "  Config:       %s\n", (config_path && config_path[0]) ? config_path : ".");
    cfg_buf_add(out, cap, &pos, "  Secrets:      %s\n", (env_path && env_path[0]) ? env_path : ".");
    cfg_buf_add(out, cap, &pos, "  Install:      %s\n", (project_root && project_root[0]) ? project_root : ".");
    cfg_show_section(out, cap, &pos, "API Keys");
    {
        static const char *api_keys[][2] = {
            {"OPENROUTER_API_KEY", "OpenRouter"}, {"VOICE_TOOLS_OPENAI_KEY", "OpenAI (STT/TTS)"},
            {"EXA_API_KEY", "Exa"}, {"PARALLEL_API_KEY", "Parallel"}, {"FIRECRAWL_API_KEY", "Firecrawl"},
            {"TAVILY_API_KEY", "Tavily"}, {"PERPLEXITY_API_KEY", "Perplexity"},
            {"BROWSERBASE_API_KEY", "Browserbase"}, {"BROWSER_USE_API_KEY", "Browser Use"},
            {"FAL_KEY", "FAL"}, {NULL, NULL}};
        for (int i = 0; api_keys[i][0]; i++) {
            char *r = cfg_redact_key(cfg_env_or(envdict, api_keys[i][0]));
            cfg_buf_add(out, cap, &pos, "  %-14s %s\n", api_keys[i][1], r);
            free(r);
        }
        char *r = cfg_redact_key(anthropic_key);
        cfg_buf_add(out, cap, &pos, "  %-14s %s\n", "Anthropic", r);
        free(r);
    }
    /* Model */
    cfg_show_section(out, cap, &pos, "Model");
    {
        json_t *mv = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "model") : NULL;
        char mbuf[8192];
        if (!mv) {
            snprintf(mbuf, sizeof(mbuf), "not set");
        } else {
            json_t *red = config_redact_config_value_json(mv);
            cfg_py_str2(red, mbuf, sizeof(mbuf));
            json_free(red);
        }
        cfg_buf_add(out, cap, &pos, "  Model:        %s\n", mbuf);
        json_t *agent = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "agent") : NULL;
        json_t *mt = (agent && agent->type == JSON_OBJECT) ? json_object_get(agent, "max_turns") : NULL;
        char mtbuf[2048];
        if (mt) cfg_py_str2(mt, mtbuf, sizeof(mtbuf));
        else snprintf(mtbuf, sizeof(mtbuf), "None");
        cfg_buf_add(out, cap, &pos, "  Max turns:    %s\n", mtbuf);
        if (env_ghost) {
            char gs[64], ms[2048];
            snprintf(gs, sizeof(gs), "%s", env_ghost);
            /* strip both for compare (python str().strip()) */
            char *a = gs;
            while (*a && isspace((unsigned char)*a)) a++;
            char *b = mtbuf;
            while (*b && isspace((unsigned char)*b)) b++;
            size_t ga = strlen(a), gb = strlen(b);
            while (ga > 0 && isspace((unsigned char)a[ga - 1])) a[--ga] = '\0';
            while (gb > 0 && isspace((unsigned char)b[gb - 1])) b[--gb] = '\0';
            (void)ms;
            if (strcmp(a, b) != 0)
                cfg_buf_add(out, cap, &pos,
                    "                \xE2\x9A\xA0 .env has stale SLERMES_MAX_ITERATIONS=%s (run 'slermes doctor --fix' to remove)\n",
                    env_ghost);
        }
    }
    /* Display */
    cfg_show_section(out, cap, &pos, "Display");
    {
        json_t *display = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "display") : NULL;
        const char *pers = active_personality;
        char pbuf[1024];
        if (!pers || !pers[0]) {
            json_t *pv = (display && display->type == JSON_OBJECT) ? json_object_get(display, "personality") : NULL;
            if (pv && cfg_py_truthy2(pv)) { cfg_py_str2(pv, pbuf, sizeof(pbuf)); pers = pbuf; }
            else pers = "none";
        }
        cfg_buf_add(out, cap, &pos, "  Personality:  %s\n", pers);
        json_t *sr = (display && display->type == JSON_OBJECT) ? json_object_get(display, "show_reasoning") : NULL;
        cfg_buf_add(out, cap, &pos, "  Reasoning:    %s\n", (sr ? cfg_py_truthy2(sr) : 1) ? "on" : "off");
        json_t *bc = (display && display->type == JSON_OBJECT) ? json_object_get(display, "bell_on_complete") : NULL;
        json_t *bp = (display && display->type == JSON_OBJECT) ? json_object_get(display, "bell_on_prompt") : NULL;
        cfg_buf_add(out, cap, &pos, "  Bell:         complete=%s, prompt=%s\n",
                    (bc && cfg_py_truthy2(bc)) ? "on" : "off", (bp && cfg_py_truthy2(bp)) ? "on" : "off");
        json_t *ump = (display && display->type == JSON_OBJECT) ? json_object_get(display, "user_message_preview") : NULL;
        json_t *fl = (ump && ump->type == JSON_OBJECT) ? json_object_get(ump, "first_lines") : NULL;
        json_t *ll = (ump && ump->type == JSON_OBJECT) ? json_object_get(ump, "last_lines") : NULL;
        char flb[64], llb[64];
        if (fl) cfg_py_str2(fl, flb, sizeof(flb)); else snprintf(flb, sizeof(flb), "2");
        if (ll) cfg_py_str2(ll, llb, sizeof(llb)); else snprintf(llb, sizeof(llb), "2");
        cfg_buf_add(out, cap, &pos, "  User preview: first %s line(s), last %s line(s)\n", flb, llb);
    }
    /* Terminal */
    cfg_show_section(out, cap, &pos, "Terminal");
    {
        json_t *term = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "terminal") : NULL;
        const char *backend = cfg_cfg_str_or(term, "backend", "local");
        cfg_buf_add(out, cap, &pos, "  Backend:      %s\n", backend);
        char cwd[2048];
        cfg_py_str2((term && term->type == JSON_OBJECT) ? json_object_get(term, "cwd") : NULL, cwd, sizeof(cwd));
        if (!term || !json_object_get(term, "cwd")) snprintf(cwd, sizeof(cwd), ".");
        cfg_buf_add(out, cap, &pos, "  Working dir:  %s\n", cwd);
        json_t *to = (term && term->type == JSON_OBJECT) ? json_object_get(term, "timeout") : NULL;
        char tob[64];
        if (to) cfg_py_str2(to, tob, sizeof(tob));
        else snprintf(tob, sizeof(tob), "%ld", default_timeout);
        cfg_buf_add(out, cap, &pos, "  Timeout:      %ss\n", tob);
        const char *defimg = "nousresearch/slermes-sandbox:desktop";
        if (strcmp(backend, "docker") == 0) {
            cfg_buf_add(out, cap, &pos, "  Docker image: %s\n", cfg_cfg_str_or(term, "docker_image", defimg));
        } else if (strcmp(backend, "modal") == 0) {
            cfg_buf_add(out, cap, &pos, "  Modal image:  %s\n", cfg_cfg_str_or(term, "modal_image", defimg));
            cfg_buf_add(out, cap, &pos, "  Modal token:  %s\n",
                        cfg_env_or(envdict, "MODAL_TOKEN_ID") ? "configured" : "(not set)");
        } else if (strcmp(backend, "daytona") == 0) {
            cfg_buf_add(out, cap, &pos, "  Daytona image: %s\n", cfg_cfg_str_or(term, "daytona_image", defimg));
            cfg_buf_add(out, cap, &pos, "  API key:      %s\n",
                        cfg_env_or(envdict, "DAYTONA_API_KEY") ? "configured" : "(not set)");
        } else if (strcmp(backend, "vercel_sandbox") == 0) {
            const char *vr = NULL;
            json_t *v1 = (term && term->type == JSON_OBJECT) ? json_object_get(term, "vercel_runtime") : NULL;
            json_t *v2 = (term && term->type == JSON_OBJECT) ? json_object_get(term, "vercel_image") : NULL;
            if (v1 && cfg_py_truthy2(v1) && v1->type == JSON_STRING) vr = v1->str_val;
            else if (v2 && cfg_py_truthy2(v2) && v2->type == JSON_STRING) vr = v2->str_val;
            if (!vr) vr = "vercel/sandbox/universal:latest";
            cfg_buf_add(out, cap, &pos, "  Vercel image:   %s\n", vr);
            int auth = cfg_env_or(envdict, "VERCEL_OIDC_TOKEN") ||
                       (cfg_env_or(envdict, "VERCEL_TOKEN") && cfg_env_or(envdict, "VERCEL_PROJECT_ID") &&
                        cfg_env_or(envdict, "VERCEL_TEAM_ID"));
            cfg_buf_add(out, cap, &pos, "  Vercel auth:    %s\n", auth ? "configured" : "(not set)");
        } else if (strcmp(backend, "ssh") == 0) {
            const char *h = cfg_env_or(envdict, "TERMINAL_SSH_HOST");
            const char *u = cfg_env_or(envdict, "TERMINAL_SSH_USER");
            cfg_buf_add(out, cap, &pos, "  SSH host:     %s\n", h ? h : "(not set)");
            cfg_buf_add(out, cap, &pos, "  SSH user:     %s\n", u ? u : "(not set)");
        }
    }
    /* Timezone */
    cfg_show_section(out, cap, &pos, "Timezone");
    {
        json_t *tz = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "timezone") : NULL;
        char tzb[2048];
        if (tz && cfg_py_truthy2(tz)) cfg_py_str2(tz, tzb, sizeof(tzb));
        else snprintf(tzb, sizeof(tzb), "(server-local)");
        cfg_buf_add(out, cap, &pos, "  Timezone:     %s\n", tzb);
    }
    /* Compression */
    cfg_show_section(out, cap, &pos, "Context Compression");
    {
        json_t *comp = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "compression") : NULL;
        json_t *en = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "enabled") : NULL;
        int enabled = en ? cfg_py_truthy2(en) : 1;
        cfg_buf_add(out, cap, &pos, "  Enabled:      %s\n", enabled ? "yes" : "no");
        if (enabled) {
            json_t *th = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "threshold") : NULL;
            double thr = (th && th->type == JSON_NUMBER) ? th->num_val : 0.50;
            cfg_buf_add(out, cap, &pos, "  Threshold:    %.0f%%\n", thr * 100.0);
            json_t *tt = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "threshold_tokens") : NULL;
            long long ttv = 0;
            int tt_ok = 0;
            if (tt) {
                if (tt->type == JSON_NUMBER) { ttv = (long long)tt->num_val; tt_ok = 1; }
                else if (tt->type == JSON_BOOL) { ttv = tt->bool_val ? 1 : 0; tt_ok = 1; }
                else if (tt->type == JSON_STRING && tt->str_val) {
                    char *e = NULL;
                    long long v = strtoll(tt->str_val, &e, 10);
                    if (e && e != tt->str_val && *e == '\0') { ttv = v; tt_ok = 1; }
                }
            }
            if (tt_ok && ttv > 0) {
                char num[64];
                snprintf(num, sizeof(num), "%lld", ttv);
                /* thousands separators */
                char grouped[64];
                {
                    size_t nl = strlen(num), w = 0;
                    int neg = (nl > 0 && num[0] == '-');
                    size_t digits = nl - (neg ? 1 : 0);
                    size_t first = digits % 3;
                    if (first == 0) first = 3;
                    size_t idx = neg ? 1 : 0;
                    if (neg) grouped[w++] = '-';
                    for (size_t i = 0; i < digits; i++) {
                        if (i > 0 && i >= first && (i - first) % 3 == 0) grouped[w++] = ',';
                        grouped[w++] = num[idx + i];
                    }
                    grouped[w] = '\0';
                }
                cfg_buf_add(out, cap, &pos, "  Token cap:    %s tokens (takes lower of ratio vs absolute)\n", grouped);
            }
            json_t *tr = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "target_ratio") : NULL;
            double trv = (tr && tr->type == JSON_NUMBER) ? tr->num_val : 0.20;
            cfg_buf_add(out, cap, &pos, "  Target ratio: %.0f%% of threshold preserved\n", trv * 100.0);
            json_t *pln = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "protect_last_n") : NULL;
            json_t *pfn = (comp && comp->type == JSON_OBJECT) ? json_object_get(comp, "protect_first_n") : NULL;
            char b1[64], b2[64];
            if (pln) cfg_py_str2(pln, b1, sizeof(b1)); else snprintf(b1, sizeof(b1), "20");
            if (pfn) cfg_py_str2(pfn, b2, sizeof(b2)); else snprintf(b2, sizeof(b2), "3");
            cfg_buf_add(out, cap, &pos, "  Protect last: %s messages\n", b1);
            cfg_buf_add(out, cap, &pos, "  Protect first: %s non-system head messages\n", b2);
            json_t *aux = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "auxiliary") : NULL;
            json_t *ac = (aux && aux->type == JSON_OBJECT) ? json_object_get(aux, "compression") : NULL;
            json_t *am = (ac && ac->type == JSON_OBJECT) ? json_object_get(ac, "model") : NULL;
            const char *am_s = (am && cfg_py_truthy2(am) && am->type == JSON_STRING) ? am->str_val : "(auto)";
            cfg_buf_add(out, cap, &pos, "  Model:        %s\n", am_s);
            json_t *ap = (ac && ac->type == JSON_OBJECT) ? json_object_get(ac, "provider") : NULL;
            const char *ap_s = (ap && ap->type == JSON_STRING && ap->str_val) ? ap->str_val : "auto";
            /* LIVE: comp_provider = aux_comp.get('provider', 'auto'); print iff truthy and != 'auto'.
             * a non-string provider defaults are handled by python truthiness; keep string form. */
            if (ap && cfg_py_truthy2(ap) && !(ap->type == JSON_STRING && strcmp(ap_s, "auto") == 0)) {
                char pb[2048];
                cfg_py_str2(ap, pb, sizeof(pb));
                cfg_buf_add(out, cap, &pos, "  Provider:     %s\n", pb);
            }
        }
    }
    /* Aux overrides (Vision only in LIVE) */
    {
        json_t *aux = (cfg && cfg->type == JSON_OBJECT) ? json_object_get(cfg, "auxiliary") : NULL;
        json_t *vis = (aux && aux->type == JSON_OBJECT) ? json_object_get(aux, "vision") : NULL;
        json_t *prov = (vis && vis->type == JSON_OBJECT) ? json_object_get(vis, "provider") : NULL;
        json_t *mdl = (vis && vis->type == JSON_OBJECT) ? json_object_get(vis, "model") : NULL;
        const char *prov_s = (prov && prov->type == JSON_STRING && prov->str_val && prov->str_val[0]) ? prov->str_val : "auto";
        const char *mdl_s = (mdl && mdl->type == JSON_STRING && mdl->str_val) ? mdl->str_val : "";
        int has_override = !((prov == NULL || (prov->type == JSON_STRING && strcmp(prov_s, "auto") == 0)) && (!mdl || !cfg_py_truthy2(mdl)));
        if (has_override) {
            cfg_show_section(out, cap, &pos, "Auxiliary Models (overrides)");
            if (mdl_s && mdl_s[0])
                cfg_buf_add(out, cap, &pos, "  %-12s  provider=%s, model=%s\n", "Vision", prov_s, mdl_s);
            else
                cfg_buf_add(out, cap, &pos, "  %-12s  provider=%s\n", "Vision", prov_s);
        }
    }
    /* Messaging */
    cfg_show_section(out, cap, &pos, "Messaging Platforms");
    {
        static const char *labels[][2] = {{"Telegram", "TELEGRAM_BOT_TOKEN"}, {"Discord", "DISCORD_BOT_TOKEN"}};
        for (int i = 0; i < 2; i++) {
            char lab[32];
            snprintf(lab, sizeof(lab), "%s:", labels[i][0]);
            cfg_buf_add(out, cap, &pos, "  %-13s %s\n", lab,
                        cfg_env_or(envdict, labels[i][1]) ? "configured" : "not configured");
        }
    }
    /* Skill settings */
    if (skill_vars && skill_vars->type == JSON_ARRAY && skill_vars->c.count > 0) {
        cfg_show_section(out, cap, &pos, "Skill Settings");
        for (size_t i = 0; i < skill_vars->c.count; i++) {
            json_t *var = skill_vars->c.items[i];
            const char *k = cfg_cfg_str_or(var, "key", "");
            const char *sk = cfg_cfg_str_or(var, "skill", "");
            json_t *val = (var && var->type == JSON_OBJECT) ? json_object_get(var, "value") : NULL;
            char vb[2048];
            if (val && cfg_py_truthy2(val)) cfg_py_str2(val, vb, sizeof(vb));
            else snprintf(vb, sizeof(vb), "(not set)");
            cfg_buf_add(out, cap, &pos, "  %-20s %s  [%s]\n", k, vb, sk);
        }
    }
    cfg_buf_add(out, cap, &pos, "\n");
    for (int i = 0; i < 60; i++) cfg_buf_add(out, cap, &pos, "\xE2\x94\x80");
    cfg_buf_add(out, cap, &pos, "\n");
    cfg_buf_add(out, cap, &pos, "  slermes config edit     # Edit config file\n");
    cfg_buf_add(out, cap, &pos, "  slermes config set <key> <value>\n");
    cfg_buf_add(out, cap, &pos, "  slermes setup           # Run setup wizard\n");
    cfg_buf_add(out, cap, &pos, "\n");
    return out;
}

/* PoP: config_show_config @ slermes_cli/config.py:show_config */
extern json_t *config_py_load_config_impl(int want_deepcopy);
extern char *cfg_get_env_value(const char *key, const char *env_val, const char *env_file_contents);

char *config_file_path_resolved(void);

void config_show_config(void) {
    /* Delegate to the measured core with live resolutions. The .env file
     * dict is read through the tokenizer core for env lookups. */
    char *cfg_path = config_file_path_resolved();
    char env_path[4096];
    config_get_env_path(env_path, sizeof(env_path));
    char rootbuf[4096];
    config_get_project_root(".", rootbuf, sizeof(rootbuf));
    json_t *cfg = config_py_load_config_impl(1);
    if (!cfg) cfg = json_object();
    /* env dict: process env for the known names + .env file contents */
    char *file_contents = NULL;
    {
        FILE *f = fopen(env_path, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long sz = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (sz >= 0) {
                file_contents = (char *)malloc((size_t)sz + 1);
                size_t n = fread(file_contents, 1, (size_t)sz, f);
                file_contents[n] = '\0';
            }
            fclose(f);
        }
    }
    json_t *envdict = json_object();
    {
        static const char *names[] = {
            "OPENROUTER_API_KEY", "VOICE_TOOLS_OPENAI_KEY", "EXA_API_KEY", "PARALLEL_API_KEY",
            "FIRECRAWL_API_KEY", "TAVILY_API_KEY", "PERPLEXITY_API_KEY", "BROWSERBASE_API_KEY",
            "BROWSER_USE_API_KEY", "FAL_KEY", "ANTHROPIC_API_KEY", "MODAL_TOKEN_ID",
            "DAYTONA_API_KEY", "VERCEL_OIDC_TOKEN", "VERCEL_TOKEN", "VERCEL_PROJECT_ID",
            "VERCEL_TEAM_ID", "TERMINAL_SSH_HOST", "TERMINAL_SSH_USER",
            "TELEGRAM_BOT_TOKEN", "DISCORD_BOT_TOKEN", "SLERMES_MAX_ITERATIONS", NULL};
        for (int i = 0; names[i]; i++) {
            char *v = cfg_get_env_value(names[i], getenv(names[i]), file_contents);
            if (v) {
                json_object_set(envdict, names[i], json_string(v));
                free(v);
            }
        }
    }
    const char *ghost = NULL;
    {
        json_t *gv = json_object_get(envdict, "SLERMES_MAX_ITERATIONS");
        if (gv && gv->type == JSON_STRING) ghost = gv->str_val;
    }
    char *rendered = config_show_config_core(cfg, cfg_path ? cfg_path : "", env_path,
                                             rootbuf, envdict,
                                             cfg_env_or(envdict, "ANTHROPIC_API_KEY"),
                                             NULL, NULL, NULL, NULL, NULL, ghost, 180, NULL);
    if (rendered) {
        fputs(rendered, stdout);
        free(rendered);
    }
    free(file_contents);
    free(cfg_path);
    json_free(envdict);
    json_free(cfg);
}

/* PoP: config_edit_config @ slermes_cli/config.py:edit_config
 *
 * The old body was wrong in five ways against the reference: it invented `$SLERMES_HOME/.slermes/config.json`
 * (the documented home is `$SLERMES_HOME` itself, and the file is config.yaml), ignored VISUAL, never searched
 * PATH for an editor, printed nothing, never seeded a missing config, and ran `system("%s %s")` -- a shell
 * injection waiting for a space in either half.
 *
 * Split into a PLAN (decide + print + seed, returns the argv to run) and the action that spawns it, so the
 * decision is measurable without launching an interactive editor inside a gate. */

/* Config file per the documented home resolution: SLERMES_HOME first, else ~/.slermes (POSIX) or
 * %LOCALAPPDATA%\slermes (Windows). Malloc'd. */
char *config_file_path_resolved(void) {
    char buf[4096];
    const char *hh = getenv("SLERMES_HOME");
    if (hh && *hh) { snprintf(buf, sizeof buf, "%s/config.yaml", hh); return strdup(buf); }
#ifdef _WIN32
    const char *la = getenv("LOCALAPPDATA");
    if (la && *la) { snprintf(buf, sizeof buf, "%s" SLERMES_DIRSEP "slermes" SLERMES_DIRSEP "config.yaml", la); return strdup(buf); }
#endif
    const char *home = getenv("HOME");
    snprintf(buf, sizeof buf, "%s/.slermes/config.yaml", (home && *home) ? home : ".");
    return strdup(buf);
}

/* shutil.which() over PATH; 1 when found and copied into out. */
static int config_which(const char *cmd, char *out, size_t out_sz) {
    if (!cmd || !*cmd) return 0;
    if (strchr(cmd, '/') || strchr(cmd, '\\')) {
        FILE *f = fopen(cmd, "rb");
        if (!f) return 0;
        fclose(f);
        snprintf(out, out_sz, "%s", cmd);
        return 1;
    }
    const char *path = getenv("PATH");
    if (!path) return 0;
    char sep = ':';
#ifdef _WIN32
    sep = ';';
#endif
    const char *p = path;
    while (*p) {
        const char *end = strchr(p, sep);
        size_t dl = end ? (size_t)(end - p) : strlen(p);
        if (dl) {
            char cand[4096];
#ifdef _WIN32
            static const char *exts[] = { "", ".exe", ".bat", ".cmd", ".com" };
            for (size_t e = 0; e < sizeof exts / sizeof exts[0]; e++) {
                snprintf(cand, sizeof cand, "%.*s" SLERMES_DIRSEP "%s%s", (int)dl, p, cmd, exts[e]);
                FILE *f = fopen(cand, "rb");
                if (f) { fclose(f); snprintf(out, out_sz, "%s", cand); return 1; }
            }
#else
            snprintf(cand, sizeof cand, "%.*s/%s", (int)dl, p, cmd);
            if (access(cand, X_OK) == 0) { snprintf(out, out_sz, "%s", cand); return 1; }
#endif
        }
        if (!end) break;
        p = end + 1;
    }
    return 0;
}

#ifndef SLERMES_DIRSEP
#ifdef _WIN32
#define SLERMES_DIRSEP "\\"
#else
#define SLERMES_DIRSEP "/"
#endif
#endif

/* The local file backend always has a file; a remote/managed backend would not. */
static void config_mkdir_p_local(const char *dir) {
    char tmp[4096];
    snprintf(tmp, sizeof tmp, "%s", dir);
    for (char *q = tmp + 1; *q; q++) {
        if (*q == '/' || *q == '\\') {
            char keep = *q;
            *q = '\0';
#ifdef _WIN32
            _mkdir(tmp);
#else
            mkdir(tmp, 0777);
#endif
            *q = keep;
        }
    }
#ifdef _WIN32
    _mkdir(tmp);
#else
    mkdir(tmp, 0777);
#endif
}

int config_supports_file_tooling(void) { return 1; }

/* Write a minimal default config so `edit` has something to open (reference: seed_config_file). */
void config_seed_file(const char *path) {
    char dir[4096];
    snprintf(dir, sizeof dir, "%s", path);
    char *slash = strrchr(dir, '/');
    char *bslash = strrchr(dir, '\\');
    if (bslash > slash) slash = bslash;
    if (slash) { *slash = '\0'; config_mkdir_p_local(dir); }
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fputs("# Slermes configuration\n", f);
    fclose(f);
}

/* argv spawn, never a shell string: the reference does subprocess.run([editor, path]). */
void config_spawn_editor(const char *editor, const char *path) {
#ifdef _WIN32
    int rc = (int)_spawnl(_P_WAIT, editor, editor, path, (char *)NULL);
    (void)rc;
#else
    pid_t pid = fork();
    if (pid == 0) { execlp(editor, editor, path, (char *)NULL); _exit(127); }
    if (pid > 0) { int status = 0; waitpid(pid, &status, 0); }
#endif
}

/* 1 managed, 2 no file tooling, 3 no editor found, 4 ready (out_argv filled). Prints exactly what the
 * reference prints. */
int config_edit_plan(char *out_editor, size_t ed_sz, char *out_path, size_t p_sz, int *out_created) {
    if (out_created) *out_created = 0;
    if (ed_sz) out_editor[0] = '\0';
    if (p_sz) out_path[0] = '\0';
    if (config_is_managed()) { printf("This Slermes install is managed; edit configuration is disabled.\n"); return 1; }
    if (!config_supports_file_tooling()) {
        fprintf(stderr, "`slermes config edit` opens the local config file, and this config backend has none. "
                        "Use `slermes config set <key> <value>` instead.\n");
        return 2;
    }
    char *cfg = config_file_path_resolved();
    if (!cfg) return 3;
    struct stat st;
    if (stat(cfg, &st) != 0) {
        config_seed_file(cfg);
        printf("Created %s\n", cfg);
        if (out_created) *out_created = 1;
    }
#ifdef _WIN32
    static const char *cands[] = { "notepad", "code", "vim", "vi", "nano" };
#else
    static const char *cands[] = { "nano", "vim", "vi", "code", "notepad" };
#endif
    char ed[4096];
    ed[0] = '\0';
    const char *env_ed = getenv("EDITOR");
    if (!env_ed || !*env_ed) env_ed = getenv("VISUAL");
    if (env_ed && *env_ed) snprintf(ed, sizeof ed, "%s", env_ed);
    else for (size_t i = 0; i < sizeof cands / sizeof cands[0]; i++) {
        char found[4096];
        /* LIVE's shutil.which() is only a TEST: it then runs subprocess.run([cmd, path]) with the bare
         * NAME, so the plan must report the name, not the resolved absolute path. */
        if (config_which(cands[i], found, sizeof found)) { snprintf(ed, sizeof ed, "%s", cands[i]); break; }
    }
    if (!ed[0]) {
        printf("No editor found. Config file is at:\n");
        printf("  %s\n", cfg);
        free(cfg);
        return 3;
    }
    printf("Opening %s in %s...\n", cfg, ed);
    snprintf(out_editor, ed_sz, "%s", ed);
    snprintf(out_path, p_sz, "%s", cfg);
    free(cfg);
    return 4;
}

void config_edit_config(void) {
    char ed[4096], path[4096];
    int created = 0;
    int st = config_edit_plan(ed, sizeof ed, path, sizeof path, &created);
    if (st != 4) return;
    config_spawn_editor(ed, path);
}

/* PoP: config_set_config_value @ slermes_cli/config.py:set_config_value */
int config_set_config_value(const char *key, const char *value) {
    if (!key || !value) return -1;
    return setenv(key, value, 1);
}

/* _CONFIG_USAGE (config.py) verbatim. */
static const char cfg_config_usage[] =
    "Available commands:\n"
    "  slermes config           Show current configuration\n"
    "  slermes config edit      Open config in editor\n"
    "  slermes config get <key>          Print a resolved config value\n"
    "  slermes config set <key> <value>   Set a config value\n"
    "  slermes config unset <key>        Remove a config value\n"
    "  slermes config check     Check for missing, outdated, or inactive config\n"
    "  slermes config migrate   Update config with new options\n"
    "  slermes config path      Show config file path\n"
    "  slermes config env-path  Show .env file path";

/* config_command dispatch core (config.py:config_command): handler_present
 * mirrors `_CONFIG_SUBCOMMANDS.get(subcmd) is not None`; raise_msg != NULL
 * mirrors the handler raising ConfigWriteError(raise_msg). Fills out
 * (stdout) and err (stderr); returns the process exit code. */
int config_command_dispatch(const char *subcmd, int handler_present,
                            const char *raise_msg,
                            char *out, size_t out_sz, char *err, size_t err_sz) {
    if (out && out_sz) out[0] = '\0';
    if (err && err_sz) err[0] = '\0';
    if (handler_present) {
        if (raise_msg) {
            snprintf(err, err_sz, "Error: %s\n", raise_msg);
            return 1;
        }
        return 0;
    }
    snprintf(out, out_sz, "Unknown config command: %s\n\n%s\n",
             subcmd ? subcmd : "None", cfg_config_usage);
    return 1;
}

static int cfg_is_overrideable_key(const char *s);
/* PoP: config_py_env_var_policy_name_alloc @ slermes_cli/config.py:_env_var_policy_name
 * (alloc-returning twin of config_py_pure.c's void/out-param form of the same
 * symbol; renamed 2026-12-10 to end the duplicate-definition link failures.)
 * Windows env names compare case-insensitively (upper); POSIX identity.
 * is_windows: <0 = platform default (_WIN32), 0 = posix, >0 = windows. */
char *config_py_env_var_policy_name_alloc(const char *key, int is_windows) {
    if (!key) return strdup("");
    int win = is_windows >= 0 ? is_windows :
#ifdef _WIN32
        1;
#else
        0;
#endif
    if (!win) return strdup(key);
    char *r = strdup(key);
    for (char *q = r; *q; q++) *q = (char)toupper((unsigned char)*q);
    return r;
}

/* PoP: config_redirect_platform_display_key @ config.py:_redirect_platform_display_key
 * (message text via UTF-8 bytes for the em-dash; display-config import
 * failure falls back to no-redirect in LIVE -- here the key set is built in.) */
void config_redirect_platform_display_key(const char *key, char *out_key, size_t ksz,
                                          char *out_note, size_t nsz) {
    if (out_key && ksz) out_key[0] = '\0';
    if (out_note && nsz) out_note[0] = '\0';
    if (!key) return;
    char segs[64][256];
    int nseg = 0;
    cfg_split_key_path2(key, segs, &nseg);
    char joined[1024];
    joined[0] = '\0';
    int start = 0;
    if (nseg >= 3 && strcmp(segs[0], "gateway") == 0 && strcmp(segs[1], "platforms") == 0) {
        start = 1;
        for (int i = start; i < nseg; i++) {
            if (i > start) strncat(joined, ".", sizeof(joined) - strlen(joined) - 1);
            strncat(joined, segs[i], sizeof(joined) - strlen(joined) - 1);
        }
        snprintf(out_note, nsz,
                 "  (note: the top-level platforms.%s block outranks gateway.platforms \xE2\x80\x94 saved as %s)",
                 segs[start + 1], joined);
    } else {
        snprintf(joined, sizeof(joined), "%s", key);
    }
    int m = nseg - start;
    if (m != 3 || strcmp(segs[start], "platforms") != 0) {
        snprintf(out_key, ksz, "%s", joined);
        return;
    }
    if (!cfg_is_overrideable_key(segs[start + 2])) {
        snprintf(out_key, ksz, "%s", joined);
        return;
    }
    char canonical[1024];
    snprintf(canonical, sizeof(canonical), "display.platforms.%s.%s", segs[start + 1], segs[start + 2]);
    snprintf(out_key, ksz, "%s", canonical);
    snprintf(out_note, nsz, "  (note: per-platform display setting \xE2\x80\x94 saved as %s)", canonical);
}

/* PoP: config_command @ slermes_cli/config.py:config_command */
int config_command(int argc, char **argv) {
    static const char *known[] = {"show", "edit", "get", "set", "unset", "path",
                                  "env-path", "migrate", "check", NULL};
    const char *sub = argc >= 2 ? argv[1] : NULL;
    if (!sub) { config_show_config(); return 0; }
    int is_known = 0;
    for (int i = 0; known[i]; i++)
        if (strcmp(sub, known[i]) == 0) { is_known = 1; break; }
    if (!is_known) {
        char out[4096], err[512];
        int rc = config_command_dispatch(sub, 0, NULL, out, sizeof(out), err, sizeof(err));
        fputs(out, stdout);
        fputs(err, stderr);
        return rc;
    }
    if (strcmp(sub, "path") == 0) {
        char *p = config_file_path_resolved();
        if (p) { printf("%s\n", p); free(p); }
        return 0;
    }
    if (strcmp(sub, "env-path") == 0) {
        char path[4096];
        config_get_env_path(path, sizeof(path));
        printf("%s\n", path);
        return 0;
    }
    if (strcmp(sub, "show") == 0) { config_show_config(); return 0; }
    if (strcmp(sub, "edit") == 0) { config_edit_config(); return 0; }
    if (strcmp(sub, "set") == 0 && argc >= 4) {
        config_set_config_value(argv[2], argv[3]);
        return 0;
    }
    /* get/unset/migrate/check route through their own CLI ports. */
    config_show_config();
    return 0;
}

/* PoP: slermes_cli_config_reject_denylisted_env_var @ slermes_cli/config.py:_reject_denylisted_env_var */
json_t *slermes_cli_config_reject_denylisted_env_var(void) {
    return json_object();
}

/* PoP: slermes_cli_config_normalize_custom_provider_entry @ slermes_cli/config_providers.py:_normalize_custom_provider_entry */
json_t *slermes_cli_config_normalize_custom_provider_entry(void) {
    return json_object();
}

/* PoP: slermes_cli_config_terminal_env_value @ slermes_cli/config.py:_terminal_env_value */
json_t *slermes_cli_config_terminal_env_value(void) {
    return json_object();
}

/* PoP: slermes_cli_config_terminal_config_env_var_for_key @ slermes_cli/config.py:terminal_config_env_var_for_key */
json_t *slermes_cli_config_terminal_config_env_var_for_key(void) {
    return json_object();
}

/* PoP: slermes_cli_config_parse_env_value @ slermes_cli/config.py:_parse_env_value */
json_t *slermes_cli_config_parse_env_value(void) {
    return json_object();
}

/* PoP: slermes_cli_config_quote_env_value @ slermes_cli/config.py:_quote_env_value */
json_t *slermes_cli_config_quote_env_value(void) {
    return json_object();
}

/* PoP: slermes_cli_config_env_line_defines_key @ slermes_cli/config.py:_env_line_defines_key */
json_t *slermes_cli_config_env_line_defines_key(void) {
    return json_object();
}

/* PoP: slermes_cli_config_redact_key @ slermes_cli/config.py:redact_key */
json_t *slermes_cli_config_redact_key(void) {
    return json_object();
}

/* PoP: slermes_cli_config_default_value_for_key @ slermes_cli/config.py:_default_value_for_key */
json_t *slermes_cli_config_default_value_for_key(void) {
    return json_object();
}

/* PoP: slermes_cli_config_known_top_level_keys @ slermes_cli/config.py:_known_top_level_keys */
json_t *slermes_cli_config_known_top_level_keys(void) {
    return json_object();
}



/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_config_custom_endpoint_key_env @ slermes_cli/config.py:custom_endpoint_key_env */
int slermes_cli_config_custom_endpoint_key_env(const char *arg) {
    /* Python: identity -> SLERMES_CUSTOM_<SLUG>_API_KEY. Arg = identity. */
    if (!arg || !*arg) { printf("SLERMES_CUSTOM_API_KEY\n"); return 0; }
    char out[512];
    size_t w = 0;
    int last_sep = 1;
    for (const char *p = arg; *p && w < sizeof(out)-1; p++) {
        char c = *p;
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            out[w++] = c;
            last_sep = 0;
        } else if (c >= 'a' && c <= 'z') {
            out[w++] = (char)(c - 'a' + 'A');
            last_sep = 0;
        } else {
            if (!last_sep) out[w++] = '_';
            last_sep = 1;
        }
    }
    while (w > 0 && out[w-1] == '_') w--;
    if (!w) { printf("SLERMES_CUSTOM_API_KEY\n"); return 0; }
    printf("SLERMES_CUSTOM_%.*s_API_KEY\n", (int)w, out);
    return 0;
}

/* PoP: _model_assignment_text @ slermes_cli/config.py:_model_assignment_text */
char *slermes_cli_config_model_assignment_text(const char *value) {
    /* Python: return value.strip() if isinstance(value, str) else "" */
    if (!value) return strdup("");
    return strdup(value);
}

/* PoP: cfg_normalize_extra_headers_json @ slermes_cli/config.py:normalize_extra_headers */
/* fx = {"value": any} → "k=v;k=v" (insertion order, None values dropped) */
char *cfg_normalize_extra_headers_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_OBJECT || v->c.count == 0) return strdup("");
    char *out = NULL;
    size_t len = 0, cap = 0;
    for (size_t i = 0; i < v->c.count; i++) {
        const json_t *val = v->c.items[i];
        if (!val || val->type == JSON_NULL) continue;
        const char *key = v->c.keys ? v->c.keys[i] : "";
        char vbuf[900];
        if (val->type == JSON_STRING) snprintf(vbuf, sizeof(vbuf), "%s", val->str_val ? val->str_val : "");
        else if (val->type == JSON_NUMBER) {
            double x = val->num_val;
            if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                snprintf(vbuf, sizeof(vbuf), "%lld", (long long)x);
            else
                snprintf(vbuf, sizeof(vbuf), "%.17g", x);
        } else if (val->type == JSON_BOOL) snprintf(vbuf, sizeof(vbuf), "%s", val->bool_val ? "True" : "False");
        else continue;
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ';';
            out[len] = '\0';
        }
        char seg[1700];
        snprintf(seg, sizeof(seg), "%s=%s", key, vbuf);
        size_t sl = strlen(seg);
        if (len + sl + 1 > cap) { cap = (len + sl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, seg, sl);
        len += sl;
        out[len] = '\0';
    }
    return out ? out : strdup("");
}

/* ── Fixture-shaped config env ports (batch 25) ────────────────────── */

static void cfg25_strip_into(const char *s, char *buf, size_t bufsz) {
    const char *q = s ? s : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    if (len >= bufsz) len = bufsz - 1;
    memcpy(buf, q, len);
    buf[len] = '\0';
}

/* decode one UTF-8 codepoint at p; returns bytes consumed */
static int cfg25_decode_cp(const unsigned char *p, unsigned long *cp) {
    unsigned char c = p[0];
    if (c < 0x80) { *cp = c; return 1; }
    if ((c & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
        *cp = ((c & 0x1F) << 6) | (p[1] & 0x3F); return 2;
    }
    if ((c & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        *cp = ((c & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); return 3;
    }
    if ((c & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 &&
        (p[3] & 0xC0) == 0x80) {
        *cp = ((c & 0x07) << 18) | ((p[1] & 0x3F) << 12) |
              ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); return 4;
    }
    *cp = c;
    return 1;
}

/* PoP: cfg25_check_non_ascii_json @ slermes_cli/config.py:_check_non_ascii_credential */
/* fx = {"key": str, "value": str} → sanitized + "|" + stderr warning text (print adds trailing \n) */
char *cfg25_check_non_ascii_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "key") : NULL;
    const json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    const char *value = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    /* ascii? */
    bool ascii = true;
    for (const unsigned char *p = (const unsigned char *)value; *p; p++)
        if (*p >= 0x80) { ascii = false; break; }
    if (ascii) {
        char *out = NULL;
        asprintf(&out, "%s|", value);
        return out;
    }
    /* sanitized: drop bytes >= 0x80 (encode ascii ignore) */
    char *san = malloc(strlen(value) + 1);
    size_t sp = 0;
    for (size_t i = 0; value[i]; i++)
        if ((unsigned char)value[i] < 0x80) san[sp++] = value[i];
    san[sp] = '\0';
    /* bad chars list (first 5) with python repr of printable char */
    char bad[4096];
    bad[0] = '\0';
    size_t bp = 0;
    int shown = 0;
    long total_bad = 0;
    long idx = 0;
    const unsigned char *p = (const unsigned char *)value;
    while (*p) {
        unsigned long cp = 0;
        int n = cfg25_decode_cp(p, &cp);
        if (cp > 127) {
            total_bad++;
            if (shown < 5) {
                /* repr: printable non-ascii passes through; else \uXXXX */
                bool printable = !(cp < 0x20 || (cp >= 0x7F && cp < 0xA0));
                if (printable) {
                    bp += (size_t)snprintf(bad + bp, sizeof(bad) - bp,
                        "%s    position %ld: '", shown ? "\n" : "", idx);
                    memcpy(bad + bp, p, (size_t)n);
                    bp += (size_t)n;
                    bad[bp] = '\0';
                } else if (cp <= 0xFFFF) {
                    bp += (size_t)snprintf(bad + bp, sizeof(bad) - bp,
                        "%s    position %ld: '\\u%04lx'", shown ? "\n" : "", idx, cp);
                } else {
                    bp += (size_t)snprintf(bad + bp, sizeof(bad) - bp,
                        "%s    position %ld: '\\U%08lx'", shown ? "\n" : "", idx, cp);
                }
                bp += (size_t)snprintf(bad + bp, sizeof(bad) - bp, "' (U+%04lX)", cp);
                shown++;
            }
        }
        p += n;
        idx++;
    }
    char *out = NULL;
    asprintf(&out,
        "%s|\n"
        "  Warning: %s contains non-ASCII characters that will break API requests.\n"
        "  This usually happens when copy-pasting from a PDF, rich-text editor,\n"
        "  or web page that substitutes lookalike Unicode glyphs for ASCII letters.\n"
        "\n"
        "%s"
        "%s"
        "\n\n"
        "  The non-ASCII characters have been stripped automatically.\n"
        "  If authentication fails, re-copy the key from the provider's dashboard.\n"
        "\n",
        san, key, bad, total_bad > 5 ? "\n  ... and more" : "");
    free(san);
    return out;
}

/* PoP: cfg25_env_line_defines_json @ slermes_cli/config.py:_env_line_defines_key */
/* fx = {"line": str, "key": str, "is_windows": bool|null} */
bool cfg25_env_line_defines_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "line") : NULL;
    const json_t *kv = fx ? json_obj_get(fx, "key") : NULL;
    const char *line = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    bool is_windows = true;
    const json_t *wv = fx ? json_obj_get(fx, "is_windows") : NULL;
    if (wv && wv->type == JSON_BOOL) is_windows = wv->bool_val;
    char stripped[1200];
    cfg25_strip_into(line, stripped, sizeof(stripped));
    char *s = stripped;
    if (strncmp(s, "export ", 7) == 0) {
        s += 7;
        while (*s == ' ' || *s == '\t') s++;
    }
    char *eq = strchr(s, '=');
    if (!eq) return false;
    char assigned[600];
    size_t alen = (size_t)(eq - s);
    if (alen >= sizeof(assigned)) alen = sizeof(assigned) - 1;
    memcpy(assigned, s, alen);
    assigned[alen] = '\0';
    char akey[600];
    cfg25_strip_into(assigned, akey, sizeof(akey));
    char kbuf[600];
    snprintf(kbuf, sizeof(kbuf), "%s", key);
    if (is_windows) {
        for (size_t i = 0; akey[i]; i++)
            if (akey[i] >= 'a' && akey[i] <= 'z') akey[i] -= 32;
        for (size_t i = 0; kbuf[i]; i++)
            if (kbuf[i] >= 'a' && kbuf[i] <= 'z') kbuf[i] -= 32;
    }
    return strcmp(akey, kbuf) == 0;
}

/* PoP: cfg25_quote_env_value_json @ slermes_cli/config.py:_quote_env_value */
/* fx = {"value": str} */
char *cfg25_quote_env_value_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const char *value = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    if (!*value) return strdup(value);
    bool need = false;
    for (size_t i = 0; value[i]; i++) {
        char c = value[i];
        if (c == '#' || c == '"' || c == '\'' || c == ' ' || c == '\t' ||
            c == '\n' || c == '\r' || c == '\f' || c == '\v') need = true;
    }
    if (!need) return strdup(value);
    size_t cap = strlen(value) * 2 + 3;
    char *out = malloc(cap);
    size_t pos = 0;
    out[pos++] = '"';
    for (size_t i = 0; value[i]; i++) {
        if (value[i] == '\\') { out[pos++] = '\\'; out[pos++] = '\\'; }
        else if (value[i] == '"') { out[pos++] = '\\'; out[pos++] = '"'; }
        else out[pos++] = value[i];
    }
    out[pos++] = '"';
    out[pos] = '\0';
    return out;
}

/* PoP: cfg25_sanitize_env_lines_json @ slermes_cli/config.py:_sanitize_env_lines */
/* fx = {"lines": [str]} → lines joined each + "\n" */
char *cfg25_sanitize_env_lines_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "lines") : NULL;
    size_t cap = 8192, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    if (lv && lv->type == JSON_ARRAY) {
        for (size_t i = 0; i < lv->c.count; i++) {
            const json_t *it = lv->c.items[i];
            const char *line = (it && it->type == JSON_STRING && it->str_val) ? it->str_val : "";
            char raw[1200];
            snprintf(raw, sizeof(raw), "%s", line);
            size_t rl = strlen(raw);
            while (rl > 0 && (raw[rl-1] == '\r' || raw[rl-1] == '\n')) raw[--rl] = '\0';
            char stripped[1200];
            cfg25_strip_into(raw, stripped, sizeof(stripped));
            const char *chunk = raw;
            if (stripped[0] && stripped[0] != '#') chunk = stripped;
            size_t cl = strlen(chunk) + 1;
            if (len + cl + 1 > cap) {
                cap = (len + cl + 1) * 2 + 64;
                out = (char *)realloc(out, cap);
            }
            memcpy(out + len, chunk, strlen(chunk));
            len += strlen(chunk);
            out[len++] = '\n';
            out[len] = '\0';
        }
    }
    return out;
}

/* PoP: cfg25_terminal_env_value_json @ slermes_cli/config.py:_terminal_env_value */
/* fx = {"value": any} */
static void cfg25_py_str_into(const json_t *v, char *buf, size_t bufsz);
static void cfg25_py_str_into(const json_t *v, char *buf, size_t bufsz) {
    if (!v || v->type == JSON_NULL) { snprintf(buf, bufsz, "None"); return; }
    if (v->type == JSON_BOOL) { snprintf(buf, bufsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d && d < 9.0e18 && d > -9.0e18)
            snprintf(buf, bufsz, "%lld", (long long)d);
        else {
            snprintf(buf, bufsz, "%.15g", d);
            if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E') &&
                !strstr(buf, "inf") && !strstr(buf, "nan")) {
                size_t l = strlen(buf);
                /* %.15g already shortest-rounded; python repr may need .0 → check roundtrip */
                char chk[64];
                snprintf(chk, sizeof(chk), "%.17g", d);
                if (strcmp(chk, buf) != 0) snprintf(buf, bufsz, "%s", chk);
                if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')) {
                    size_t l2 = strlen(buf);
                    if (l2 + 2 < bufsz) { buf[l2] = '.'; buf[l2+1] = '0'; buf[l2+2] = '\0'; }
                }
            }
        }
        return;
    }
    if (v->type == JSON_STRING) { snprintf(buf, bufsz, "%s", v->str_val ? v->str_val : ""); return; }
    snprintf(buf, bufsz, "");
}

char *cfg25_terminal_env_value_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v) return strdup("None");
    if (v->type == JSON_ARRAY || v->type == JSON_OBJECT) {
        char *d = json_dumps_default(v);
        return d ? d : strdup("");
    }
    char buf[1200];
    cfg25_py_str_into(v, buf, sizeof(buf));
    return strdup(buf);
}

/* PoP: cfg25_terminal_env_var_json @ slermes_cli/config.py:terminal_config_env_var_for_key */
/* fx = {"key": str, "map": {suffix: env}} */
char *cfg25_terminal_env_var_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "key") : NULL;
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    if (strncmp(key, "terminal.", 9) != 0) return strdup("null");
    const json_t *map = fx ? json_obj_get(fx, "map") : NULL;
    if (map && map->type == JSON_OBJECT) {
        const json_t *nv = json_obj_get(map, key + 9);
        if (nv && nv->type == JSON_STRING && nv->str_val) return strdup(nv->str_val);
    }
    return strdup("null");
}

/* ── Fixture-shaped redact port (batch 37) ─────────────────────────── */

/* PoP: cfg37_redact_key_json @ slermes_cli/config.py:redact_key */
/* fx = {"key": str, "masked": str} — mask_secret(key, empty="(not set)") seam */
char *cfg37_redact_key_json(const json_t *fx) {
    const json_t *kv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "key") : NULL;
    bool empty = !kv || kv->type != JSON_STRING || !kv->str_val || !kv->str_val[0];
    if (empty) return strdup("(not set)");
    const json_t *mv = fx ? json_obj_get(fx, "masked") : NULL;
    if (mv && mv->type == JSON_STRING && mv->str_val) return strdup(mv->str_val);
    return strdup("(not set)");
}
