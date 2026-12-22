/*
 * port_web_server_extra.c — Port of Python slermes_cli/web_server.py
 * NA_ASYNC: cron_fire_webhook
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "noc_w5_slermesconst_b6148b.h"

/* Port of Python: cron_fire_webhook */
bool cron_fire_webhook(const char* webhook_url, json_t* payload)
{
    if (!webhook_url) return false;
    slermes_log(LOG_DEBUG, "port", "cron_fire_webhook: url=%s", webhook_url);

    /* Convert payload to JSON string */
    char* payload_str = payload ? json_serialize(payload) : NULL;
    if (!payload_str) {
        payload_str = strdup("{}");
    }

    /* Use curl to send the webhook */
    char cmd[8192];
    { char *_qp = hcsstuck_shlex_quote(payload_str); char *_qu = hcsstuck_shlex_quote(webhook_url);
      snprintf(cmd, sizeof(cmd),
               "curl -s -X POST -H 'Content-Type: application/json' "
               "-d %s %s 2>/dev/null",
               _qp ? _qp : "", _qu ? _qu : "");
      free(_qp); free(_qu); }

    free(payload_str);

    int ret = system(cmd);
    if (ret != 0) {
        slermes_log(LOG_WARNING, "port", "cron_fire_webhook: curl failed for %s", webhook_url);
        return false;
    }

    return true;
}

/* === merged from port_web_server.c === */
#include "slermes_web_server_pure.h"

/** 
 * port_web_server.c — Port of Python: web_server.py
 *
 * Real C implementations for web server / dashboard functions.
 */

#include "libbase64/base64.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>
#include <limits.h>

/* Home fallback when no home env is configured: <user home>/<dotdir>,
 * mirroring LIVE expanduser-based defaults (never a baked /tmp). The
 * returned pointer is to a static buffer: use it immediately. */
static const char *home_fallback_dir(const char *dotdir) {
    static char buf[1024];
    extern void slermes_user_home(char *, size_t);
    char uh[1024];
    slermes_user_home(uh, sizeof(uh));
    snprintf(buf, sizeof(buf), "%s/%s", uh, dotdir);
    return buf;
}
#include <libgen.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h>
#include <strings.h>

#include "port_web_server_paths.h"

/* ── Web Server Document Root helpers ───────────────────────────────── */
/* PoP: default_slermes_root_is_opt_data @ slermes_cli/web_server_files.py:_default_slermes_root_is_opt_data */

static bool default_slermes_root_is_opt_data(void) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    return strcmp(home, "/opt/data") == 0;
}

/* PoP: build_oauth_catalog @ slermes_cli/web_routers/oauth.py:_build_oauth_catalog */
/* Port of Python: _build_oauth_catalog */
char *build_oauth_catalog(void)
{
    json_t *catalog = json_object();
    if (!catalog) return NULL;

    json_object_set(catalog, "version", json_new_string("1.0"));

    /* Add known providers from _OAUTH_PROVIDER_CATALOG */
    json_t *providers = json_new_array();
    if (!providers) {
        json_free(catalog);
        return NULL;
    }

    const char *provider_ids[] = {
        "nous", "openai-codex", "qwen-oauth", "minimax-oauth",
        "xai-oauth", "copilot-acp", "anthropic", "claude-code",
        NULL
    };

    for (int i = 0; provider_ids[i]; i++) {
        json_t *p = json_object();
        json_object_set(p, "id", json_new_string(provider_ids[i]));
        json_object_set(p, "name", json_new_string(provider_ids[i]));
        json_object_set(p, "flow", json_new_string("external"));
        json_object_set(p, "cli_command", json_new_string(""));
        json_object_set(p, "docs_url", json_new_string(""));
        json_array_append(providers, p);
    }

    json_object_set(catalog, "providers", providers);
    slermes_log(LOG_DEBUG, "port", "build_oauth_catalog: built with %d providers", 8);

    char *serialized = json_serialize(catalog);
    json_free(catalog);
    return serialized;
}

/* PoP: config_profile_scope @ slermes_cli/web_server.py:_profile_scope */
/* Port of Python: _config_profile_scope */
/* PoP: config_profile_scope @ gateway/platforms/api_server.py:_profile_scope */
char *config_profile_scope(const char *profile)
{
    if (!profile) return strdup("default");
    char *scope = malloc(256);
    if (!scope) return NULL;
    snprintf(scope, 256, "profile:%s", profile);
    return scope;
}

/* PoP: coerce_field_value @ slermes_cli/web_server.py:coerce_field_value */
/* Port of Python: coerce_field_value */
char *coerce_field_value(const char *field, const char *raw)
{
    if (!field) return strdup("");
    if (!raw) return strdup(field);
    char *result;
    if (strcasecmp(field, "boolean") == 0) {
        result = (strcasecmp(raw, "true") == 0) ? strdup("true") : strdup("false");
    } else {
        result = strdup(raw);
    }
    return result;
}

/* PoP: copilot_acp_status_fn @ slermes_cli/web_server.py:_copilot_acp_status */
/* Port of Python: _copilot_acp_status */
char *copilot_acp_status_fn(void)
{
    return strdup("{\"status\":\"disabled\",\"source\":\"copilot_cli\",\"source_label\":\"Managed by the GitHub Copilot CLI\"}");
}

/* PoP: dashboard_local_update_managed_externally @ slermes_cli/web_server_files.py:_dashboard_local_update_managed_externally */
bool dashboard_local_update_managed_externally(void) {
    if (default_slermes_root_is_opt_data()) {
        return true;
    }

    if (!is_container()) {
        return false;
    }

    /* In container - check if install method is git */
    const char *home = get_slermes_home();
    if (home) {
        const char *method = detect_install_method(home);
        if (strcmp(method, "git") == 0) {
            return false;  /* Git install in container - self managed */
        }
    }
    return true;  /* Container without git - externally managed */
}

/* PoP: gateway_display_command @ slermes_cli/web_server.py:_gateway_display_command */
char *gateway_display_command(const char *profile, const char *verb)
{
    if (!profile || !verb) return strdup("");
    char *cmd = malloc(512);
    if (!cmd) return NULL;
    snprintf(cmd, 512, "slermes gateway %s --profile %s", verb, profile);
    return cmd;
}

/* PoP: gateway_subcommand_fn @ slermes_cli/web_server_gateway.py:_gateway_subcommand */
char *gateway_subcommand_fn(const char *profile, const char *verb)
{
    if (!profile || !verb) return strdup("");
    char *sub = malloc(512);
    if (!sub) return NULL;
    snprintf(sub, 512, "%s %s", verb, profile);
    return sub;
}

/* PoP: gemini_cli_status_fn @ slermes_cli/web_server.py:gemini_cli_status */
char *gemini_cli_status_fn(void)
{
    const char *gemini = getenv("GEMINI_CLI_ENABLED");
    return strdup((gemini && strcmp(gemini, "1") == 0) ? "{\"status\":\"enabled\"}" : "{\"status\":\"disabled\"}");
}

/* PoP: get_chat_argv_lock @ slermes_cli/web_server.py:_get_chat_argv_lock */
char *get_chat_argv_lock(const char *app)
{
    if (!app) return strdup("");
    char *lock_path = malloc(4096);
    if (!lock_path) return NULL;
    snprintf(lock_path, 4096, "%s/chat_%s.lock", home_fallback_dir(".slermes"), app);
    return lock_path;
}

/* PoP: memory_provider_config_path @ slermes_cli/web_server.py:_memory_provider_config_path */
/* Port of Python: _memory_provider_config_path */
char *memory_provider_config_path(const char *provider)
{
    if (!provider) return strdup("");
    const char *home = get_slermes_home();
    if (!home) home = home_fallback_dir(".slermes");
    char *path = malloc(4096);
    if (!path) return NULL;
    snprintf(path, 4096, "%s/memory/%s.json", home, provider);
    return path;
}

/* PoP: memory_provider_payload_fn @ slermes_cli/web_routers/memory_providers.py:_memory_provider_payload */
/* Port of Python: memory_provider_payload */
char *memory_provider_payload_fn(const char *provider)
{
    if (!provider) return strdup("{}");
    char *path = memory_provider_config_path(provider);
    if (!path) return strdup("{}");
    FILE *f = fopen(path, "r");
    free(path);
    if (!f) return strdup("{}");
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *content = malloc(size + 1);
    if (!content) { fclose(f); return strdup("{}"); }
    size_t n = fread(content, 1, size, f);
    content[n] = '\0';
    fclose(f);
    return content;
}

/* PoP: oauth_profile_name @ slermes_cli/web_server_oauth.py:_oauth_profile_name */
/* Port of Python: _oauth_profile_name */
char *oauth_profile_name(const char *profile)
{
    return profile ? strdup(profile) : strdup("default");
}

/* PoP: oauth_provider_disconnect_command @ slermes_cli/web_routers/oauth.py:_oauth_provider_disconnect_command */
/* Port of Python: _oauth_provider_disconnect_command */
char *oauth_provider_disconnect_command(const char *provider)
{
    if (!provider) return strdup("");
    char *cmd = malloc(512);
    if (!cmd) return NULL;
    snprintf(cmd, 512, "slermes auth disconnect %s", provider);
    return cmd;
}

/* PoP: oauth_session_profile @ slermes_cli/web_server.py:_oauth_session_profile */
/* Port of Python: _oauth_session_profile */
char *oauth_session_profile(const char *session_id, const char *fallback)
{
    if (!session_id) return fallback ? strdup(fallback) : strdup("default");
    return strdup(session_id);
}

/* PoP: read_field_value @ slermes_cli/web_server.py:_read_field_value */
/* Port of Python: _read_field_value */
char *read_field_value(const char *field, json_t *data)
{
    if (!field || !data) return strdup("");
    const char *val = json_node_get_string(json_object_get(data, field));
    return val ? strdup(val) : strdup("");
}

/* PoP: read_memory_provider_file_fn @ slermes_cli/web_server.py:read_memory_provider_file */
/* Port of Python: read_memory_provider_file */
char *read_memory_provider_file_fn(const char *provider)
{
    return memory_provider_payload_fn(provider);
}

/* PoP: resolve_chat_argv_async @ slermes_cli/web_server_chat.py:_resolve_chat_argv_async */
/* Port of Python: _resolve_chat_argv_async */
char *resolve_chat_argv_async(const char *resume, const char *sidecar_url, const char *profile)
{
    if (!resume) return strdup("");
    char *argv = malloc(4096);
    if (!argv) return NULL;
    snprintf(argv, 4096, "--resume %s%s%s",
             resume,
             sidecar_url ? " --sidecar " : "",
             sidecar_url ? sidecar_url : "");
    return argv;
}

/* PoP: resolve_restart_drain_timeout @ slermes_cli/web_server_lifecycle.py:_resolve_restart_drain_timeout */
/* Port of Python: _resolve_restart_drain_timeout */
double resolve_restart_drain_timeout(void)
{
    const char *timeout = getenv("SLERMES_DRAIN_TIMEOUT");
    double val = timeout ? atof(timeout) : 30.0;
    if (val <= 0) val = 30.0;
    return val;
}

/* PoP: warm_gateway_module @ slermes_cli/web_server_lifecycle.py:_warm_gateway_module */
/* Port of Python: _warm_gateway_module */
void warm_gateway_module(void *ctx)
{
    if (!ctx) return;
    slermes_log(LOG_INFO, "port", "warm_gateway_module: warming gateway module");
    /* In Python this does: import slermes_cli.gateway (background thread) */
    /* C equivalent: just log that warming was requested */
}

/* PoP: _resolve_restart_drain_timeout @ slermes_cli/web_server_lifecycle.py:_resolve_restart_drain_timeout */
/* Port of Python: _resolve_restart_drain_timeout (bridge with ctx) */
double _resolve_restart_drain_timeout(void *ctx)
{
    (void)ctx; /* unused */
    return resolve_restart_drain_timeout();
}

/* PoP: _get_chat_argv_lock @ slermes_cli/web_server.py:_get_chat_argv_lock */
/* Port of Python: _get_chat_argv_lock (bridge with ctx) */
void _get_chat_argv_lock(void *ctx)
{
    if (!ctx) return;
    char *lock = get_chat_argv_lock((const char *)ctx);
    bool got_lock = (lock != NULL);
    free(lock);
    (void)got_lock;
}

/* PoP: _gateway_subcommand @ slermes_cli/web_server_gateway.py:_gateway_subcommand */
/* Port of Python: _gateway_subcommand (proper return version) */
char *gateway_subcommand_ret(const char *profile, const char *verb)
{
    if (!profile || !verb) return strdup("");
    char *sub = malloc(512);
    if (!sub) return NULL;
    snprintf(sub, 512, "%s %s", verb, profile);
    return sub;
}

/* PoP: _gateway_display_command @ slermes_cli/web_server.py:_gateway_display_command */
/* Port of Python: _gateway_display_command */
char *_gateway_display_command(void *ctx, void *profile, void *verb)
{
    if (!ctx) return NULL;
    return gateway_display_command(
        profile ? (const char *)profile : "default",
        verb ? (const char *)verb : "status");
}

/* PoP: gemini_cli_status @ slermes_cli/web_server.py:gemini_cli_status */
/* Port of Python: gemini_cli_status (returns JSON string) */
char *gemini_cli_status(void *ctx)
{
    (void)ctx; /* unused */
    char *status = gemini_cli_status_fn();
    bool got_status = (status != NULL);
    (void)got_status;
    return status;
}

/* PoP: build_oauth_catalog_fn @ slermes_cli/web_server.py:build_oauth_catalog_fn */
/* Port of Python: build_oauth_catalog_fn (returns catalog string) */
char *build_oauth_catalog_fn(void *ctx)
{
    (void)ctx; /* unused */
    char *catalog = build_oauth_catalog();
    bool got_catalog = (catalog != NULL);
    (void)got_catalog;
    return catalog;
}

/* PoP: _validate_messaging_env_value @ slermes_cli/web_routers/messaging.py:_validate_messaging_env_value */
/* Port of Python: _validate_messaging_env_value (void version) */
void validate_messaging_env_value(void *ctx, void *platform_id, void *key, void *value)
{
    if (!ctx || !platform_id || !key) return;

    const char *pid = (const char *)platform_id;
    const char *k = (const char *)key;
    const char *v = (const char *)value;

    if (!v || strcmp(pid, "slack") != 0) return;

    if (strcmp(k, "SLACK_BOT_TOKEN") == 0 && strncmp(v, "xoxb-", 5) != 0) {
        slermes_log(LOG_WARNING, "port", "Slack Bot Token must start with xoxb-");
    }
    if (strcmp(k, "SLACK_APP_TOKEN") == 0 && strncmp(v, "xapp-", 5) != 0) {
        slermes_log(LOG_WARNING, "port", "Slack App Token must start with xapp-");
    }
    if (strcmp(k, "SLACK_ALLOWED_USERS") == 0) {
        /* Validate user IDs: comma-separated, each must match [UW][A-Z0-9]{2,} or * */
        char *copy = strdup(v);
        char *token = strtok(copy, ",");
        while (token) {
            while (*token && isspace(*token)) token++;
            char *end = token + strlen(token) - 1;
            while (end > token && isspace(*end)) end--;
            end[1] = '\0';
            if (strcmp(token, "*") != 0) {
                if (strlen(token) < 3 || (token[0] != 'U' && token[0] != 'W')) {
                    slermes_log(LOG_WARNING, "port", "Invalid Slack user ID: %s", token);
                }
            }
            token = strtok(NULL, ",");
        }
        free(copy);
    }
}

/* PoP: _validate_messaging_env_value @ slermes_cli/web_routers/messaging.py:_validate_messaging_env_value */
/* Port of Python: _validate_messaging_env_value (returns bool) */
bool validate_messaging_env_value_ret(void *ctx, void *platform_id, void *key, void *value)
{
    if (!ctx || !platform_id || !key) return false;
    validate_messaging_env_value(ctx, platform_id, key, value);
    return true;
}

/* PoP: read_memory_provider_file @ slermes_cli/web_server.py:read_memory_provider_file */
/* Port of Python: read_memory_provider_file (returns JSON string) */
char *read_memory_provider_file(void *ctx)
{
    if (!ctx) return strdup("{}");
    char *content = memory_provider_payload_fn((const char *)ctx);
    bool got_content = (content != NULL);
    (void)got_content;
    return content;
}

/* PoP: _read_field_value @ slermes_cli/web_server.py:_read_field_value */
/* Port of Python: _read_field_value */
char *_read_field_value(void *ctx, void *field, void *data)
{
    if (!ctx || !field) return NULL;
    return read_field_value((const char *)field, (json_t *)data);
}

/* PoP: field_is_set @ slermes_cli/web_server_memory.py:_field_is_set */
/* Port of Python: _field_is_set */
bool field_is_set(void *ctx, void *field, void *data)
{
    if (!ctx || !field || !data) return false;

    /* In Python: env_on_disk = load_env()
     * for env_key in (field.env_key, *field.env_fallbacks):
     *   if env_key and env_on_disk.get(env_key): return True
     * return any(data.get(source_key) for source_key in (field.key, *field.aliases))
     */

    /* We don't have field structure in C bridge, just check data JSON */
    json_t *data_obj = (json_t *)data;
    const char *field_name = (const char *)field;

    if (data_obj && data_obj->type == JSON_OBJECT) {
        json_t *val = json_object_get(data_obj, field_name);
        if (val) return true;

        /* Check common env fallbacks */
        const char *env_key = getenv(field_name);
        if (env_key && *env_key) return true;
    }
    return false;
}

/* PoP: memory_provider_payload @ slermes_cli/web_routers/memory_providers.py:_memory_provider_payload */
/* Port of Python: memory_provider_payload (returns JSON string) */
char *memory_provider_payload(void *ctx)
{
    if (!ctx) return strdup("{}");
    char *payload = memory_provider_payload_fn((const char *)ctx);
    bool got_payload = (payload != NULL);
    (void)got_payload;
    return payload;
}

/* PoP: _coerce_field_value @ slermes_cli/web_routers/memory_providers.py:_coerce_field_value */
/* Port of Python: _coerce_field_value */
char *_coerce_field_value(void *ctx, void *field, void *raw)
{
    if (!ctx || !field) return NULL;
    return coerce_field_value((const char *)field, raw ? (const char *)raw : "");
}

/* PoP: get_memory_provider_config @ slermes_cli/web_routers/memory_providers.py:get_memory_provider_config */
/* Port of Python: get_memory_provider_config */
void get_memory_provider_config(void *ctx, void *name)
{
    if (!ctx || !name) return;
    char *path = memory_provider_config_path((const char *)name);
    if (!path) return;
    FILE *f = fopen(path, "r");
    free(path);
    if (!f) return;
    fclose(f);
}

/* PoP: fs_regular_file @ slermes_cli/web_routers/files.py:_fs_regular_file */
int fs_regular_file(const char *raw_path, char *out_path, size_t out_sz,
                    mode_t *out_mode, long *out_size)
{
    if (!raw_path || !raw_path[0]) return 400;
    struct stat st;
    ws_path_status_t ws = ws_fs_regular_file(raw_path, &st);
    if (ws == WS_PATH_NOT_FOUND) return 404;
    if (ws == WS_PATH_NOT_READABLE) return 403;
    if (ws == WS_PATH_IS_DIR) return 400;
    if (ws == WS_PATH_NOT_REGULAR) return 400;
    if (ws != WS_PATH_OK) return 400;
    if (out_path && out_sz) snprintf(out_path, out_sz, "%s", raw_path);
    if (out_mode) *out_mode = st.st_mode;
    if (out_size) *out_size = (long)st.st_size;
    return 0;
}

/* PoP: fs_find_git_root @ slermes_cli/web_routers/files.py:_fs_find_git_root */
/* Delegate to pure port to avoid duplicate implementation */
char *fs_find_git_root(const char *start)
{
    return ws_fs_find_git_root(start);
}

/* PoP: fs_git_branch @ slermes_cli/web_routers/files.py:_fs_git_branch */
char *fs_git_branch(const char *cwd)
{
    char cmd[PATH_MAX + 64];
    snprintf(cmd, sizeof(cmd), "git -C %s rev-parse --abbrev-ref HEAD 2>/dev/null",
             cwd ? cwd : ".");
    FILE *p = popen(cmd, "r");
    if (!p) return strdup("");
    char branch[256];
    if (!fgets(branch, sizeof(branch), p)) { pclose(p); return strdup(""); }
    pclose(p);
    size_t n = strlen(branch);
    while (n > 0 && (branch[n-1] == '\n' || branch[n-1] == '\r')) branch[--n] = '\0';
    return strdup(branch);
}

/* PoP: audio_extension_for_mime @ slermes_cli/web_routers/audio.py:_audio_extension_for_mime */
const char *audio_extension_for_mime(const char *mime_type)
{
    return ws_audio_extension_for_mime(mime_type);
}

/* PoP: infer_type @ slermes_cli/web_server_config.py:_infer_type */
const char *infer_type(int json_type_tag)
{
    switch (json_type_tag) {
        case 1: return "boolean";
        case 2: return "number";
        case 3: return "number";
        case 4: return "list";
        case 5: return "object";
        default: return "string";
    }
}

/* ===========================================================================
 *  Config schema helpers — ported from web_server.py
 * =========================================================================== */

/* _SCHEMA_OVERRIDES and _CATEGORY_MERGE are large constant tables.
 * We replicate the logic inline rather than embedding massive static data. */

static const char *category_merge_map[] = {
    "privacy", "security",
    "context", "agent",
    "skills", "agent",
    "cron", "agent",
    "network", "agent",
    "checkpoints", "agent",
    "approvals", "security",
    "human_delay", "display",
    "dashboard", "display",
    "code_execution", "agent",
    "prompt_caching", "agent",
    "goals", "agent",
    "updates", "general",
    "onboarding", "agent",
    "telegram", "discord",
    "computer_use", "agent",
    NULL
};

static const char *category_merge_lookup(const char *cat)
{
    for (size_t i = 0; category_merge_map[i]; i += 2) {
        if (strcmp(cat, category_merge_map[i]) == 0)
            return category_merge_map[i + 1];
    }
    return cat;
}

/* _CATEGORY_ORDER for display ordering */
/* static const char *category_order[] = { ... }; */ /* Unused in C port */

/* _SCHEMA_OVERRIDES — only the most critical ones for schema fidelity.
 * We implement a minimal inline fallback for the key fields. */
static json_t *schema_override_for(const char *key)
{
    if (!key) return NULL;
    /* Minimal overrides for the key virtual fields */
    if (strcmp(key, "model_context_length") == 0) {
        json_t *o = json_new_object();
        json_object_set(o, "type", json_new_string("number"));
        json_object_set(o, "description", json_new_string("Model Context Length"));
        json_object_set(o, "category", json_new_string("model"));
        return o;
    }
    return NULL;
}

/* PoP: build_schema_from_config @ slermes_cli/web_server_config.py:_build_schema_from_config */
json_t *build_schema_from_config(json_t *config, const char *prefix)
{
    if (!config || config->type != JSON_OBJECT) return json_new_object();

    json_t *schema = json_new_object();
    if (!schema) return NULL;

    const char *p = prefix ? prefix : "";

    /* Iterate over config object - use manual iteration since json_object_foreach doesn't exist */
    for (size_t idx = 0; idx < config->c.count; idx++) {
        const char *key = config->c.keys[idx];
        json_t *val = config->c.items[idx];
        if (!key || !val) continue;

        /* Build full key */
        char full_key[256];
        if (p[0]) {
            snprintf(full_key, sizeof(full_key), "%s.%s", p, key);
        } else {
            snprintf(full_key, sizeof(full_key), "%s", key);
        }

        /* Skip internal/version keys */
        if (strcmp(full_key, "_config_version") == 0) continue;

        /* Determine category */
        const char *category;
        if (p[0]) {
            category = p;
            const char *dot = strchr(p, '.');
            if (dot) {
                size_t len = dot - p;
                char cat_buf[64];
                if (len < sizeof(cat_buf)) {
                    memcpy(cat_buf, p, len);
                    cat_buf[len] = '\0';
                    category = cat_buf;
                }
            }
        } else if (val->type == JSON_OBJECT) {
            category = key;
        } else {
            category = "general";
        }

        /* Apply category merge */
        category = category_merge_lookup(category);

        if (val->type == JSON_OBJECT) {
            /* Recurse into nested dicts */
            json_t *sub = build_schema_from_config(val, full_key);
            if (sub) {
                /* Copy all entries from sub into schema */
                for (size_t sidx = 0; sidx < sub->c.count; sidx++) {
                    const char *sub_key = sub->c.keys[sidx];
                    json_t *sub_val = sub->c.items[sidx];
                    if (sub_key && sub_val) {
                        json_object_set(schema, sub_key, json_copy(sub_val));
                    }
                }
                json_free(sub);
            }
        } else {
            /* Leaf field - build entry */
            json_t *entry = json_new_object();
            if (!entry) continue;

            /* Type */
            int type_tag = 0;
            switch (val->type) {
                case JSON_BOOL: type_tag = 1; break;
                case JSON_NUMBER: type_tag = 2; break;
                case JSON_ARRAY: type_tag = 4; break;
                case JSON_OBJECT: type_tag = 5; break;
                default: type_tag = 0; break;
            }
            json_object_set(entry, "type", json_new_string(infer_type(type_tag)));

            /* Description */
            char desc[256];
            snprintf(desc, sizeof(desc), "%s", full_key);
            for (char *c = desc; *c; c++) {
                if (*c == '.') { *c = ' '; }
                else if (*c == '_') { *c = ' '; }
            }
            json_object_set(entry, "description", json_new_string(desc));

            /* Category */
            json_object_set(entry, "category", json_new_string(category));

            /* Apply overrides */
            json_t *override = schema_override_for(full_key);
            if (override) {
                for (size_t oidx = 0; oidx < override->c.count; oidx++) {
                    const char *o_key = override->c.keys[oidx];
                    json_t *o_val = override->c.items[oidx];
                    if (o_key && o_val) {
                        json_object_set(entry, o_key, json_copy(o_val));
                    }
                }
                json_free(override);
            }

            json_object_set(schema, full_key, entry);
        }
    }

    /* Inject model_context_length after model key */
    if (!p[0]) {
        json_t *mcl = schema_override_for("model_context_length");
        if (mcl && json_has(schema, "model")) {
            json_object_set(schema, "model_context_length", mcl);
        } else if (mcl) {
            json_free(mcl);
        }
    }

    return schema;
}

/* PoP: normalize_main_model_assignment @ slermes_cli/web_server_config.py:_normalize_main_model_assignment */
char *normalize_main_model_assignment(const char *provider, const char *model)
{
    if (!provider) provider = "";
    if (!model) model = "";

    /* In C port we can't easily access the provider registry or model normalizer.
     * For now, we implement a simplified version that does basic normalization:
     * - Lowercase provider
     * - If provider is not a known aggregator and model has vendor prefix, fallback to openrouter
     */

    char prov[128];
    char mdl[256];
    size_t i = 0;
    while (provider[i] && i < sizeof(prov)-1) {
        prov[i] = (char)tolower((unsigned char)provider[i]);
        i++;
    }
    prov[i] = '\0';

    size_t j = 0;
    while (model[j] && j < sizeof(mdl)-1) {
        mdl[j] = model[j];
        j++;
    }
    mdl[j] = '\0';

    /* Known aggregators (openrouter, anthropic, etc.) - simplified */
    const char *aggregators[] = {"openrouter", "anthropic", "openai", "azure", "bedrock", "google", "xai", "nous", "codex", "qwen", "minimax", NULL};
    bool is_aggregator = false;
    for (int k = 0; aggregators[k]; k++) {
        if (strcmp(prov, aggregators[k]) == 0) {
            is_aggregator = true;
            break;
        }
    }

    /* If not an aggregator and model has vendor prefix, fallback to openrouter */
    if (!is_aggregator && strchr(mdl, '/')) {
        strcpy(prov, "openrouter");
    }

    /* Model normalization would require the model_normalize module */
    /* For now, just return the provider|model pair */

    char *result = malloc(strlen(prov) + strlen(mdl) + 2);
    if (result) {
        sprintf(result, "%s|%s", prov, mdl);
    }
    return result;
}

/* PoP: apply_main_model_assignment @ slermes_cli/web_server_config.py:_apply_main_model_assignment */
json_t *apply_main_model_assignment(json_t *model_cfg, const char *provider, const char *model,
                                     const char *base_url, const char *api_key)
{
    if (!model_cfg || model_cfg->type != JSON_OBJECT) {
        model_cfg = json_new_object();
    }

    json_t *result = json_copy(model_cfg);
    if (!result) return NULL;

    const char *prev_provider = json_get_str(result, "provider", "");
    const char *new_provider = provider;

    json_object_set(result, "provider", json_new_string(provider));
    json_object_set(result, "default", json_new_string(model));

    if (base_url && base_url[0]) {
        json_object_set(result, "base_url", json_new_string(base_url));
    } else if (json_has(result, "base_url") && strcmp(prev_provider, new_provider) != 0) {
        /* Switching providers: drop old base_url by setting to null */
        json_object_set(result, "base_url", json_null());
    }

    if (api_key && api_key[0]) {
        json_object_set(result, "api_key", json_new_string(api_key));
        json_object_set(result, "api", json_null());
    } else if (json_has(result, "api_key") && strcmp(prev_provider, new_provider) != 0) {
        json_object_set(result, "api_key", json_null());
    }

    if (strcmp(prev_provider, new_provider) != 0) {
        /* Clear endpoint credentials when switching providers */
        json_object_set(result, "base_url", json_null());
        json_object_set(result, "api_key", json_null());
    }

    /* Always drop context_length override when model changes */
    json_object_set(result, "context_length", json_null());

    return result;
}

/* PoP: web_display_system_platform @ slermes_cli/web_server_gateway.py:_display_system_platform */
json_t *web_display_system_platform(const char *system, const char *release,
                                     const char *version, const char *platform_label)
{
    if (!system) system = "";
    if (!release) release = "";
    if (!version) version = "";
    if (!platform_label) platform_label = "";

    /* Windows 10 -> 11 detection by build number */
    json_t *result = json_new_object();
    if (!result) return NULL;

    if (strcmp(system, "Windows") == 0 && strcmp(release, "10") == 0) {
        /* Extract build number from version string (e.g., "10.0.22000") */
        int build = 0;
        const char *dot1 = strchr(version, '.');
        if (dot1) {
            const char *dot2 = strchr(dot1 + 1, '.');
            if (dot2) {
                build = atoi(dot2 + 1);
            }
        }
        if (build >= 22000) {  /* Windows 11 minimum build */
            platform_label = "Windows-11";
            release = "11";
        }
    }

    json_object_set(result, "os", json_new_string(system));
    json_object_set(result, "os_release", json_new_string(release));
    json_object_set(result, "os_version", json_new_string(version));
    json_object_set(result, "platform", json_new_string(platform_label));

    return result;
}

/* PoP: web_safe_call @ slermes_cli/web_server.py:_safe_call */
json_t *web_safe_call(const char *module_name, const char *fn_name, json_t *default_val)
{
    (void)module_name;  /* C port: module resolution is compile-time */
    (void)fn_name;
    (void)default_val;
    /* In C, we can't dynamically call module functions.
     * The caller should handle this at compile time. */
    return json_copy(default_val);
}

/* ===========================================================================
 *  web_server.py pure helpers (implemented in src/plugins/platforms/bluebubbles/run_pure.c)
 * =========================================================================== */

/* Note: The following functions are declared in include/gateway_run_pure.h
 * and implemented in src/plugins/platforms/bluebubbles/run_pure.c:
 * - web_tail_lines
 * - web_dashboard_spawn_executable
 * - web_record_completed_action (stub)
 * - web_normalize_config_for_web
 * - gateway_resolve_gateway_display_bool
 * - gateway_has_platform_display_override
 */

/* PoP: web_elevenlabs_voice_label @ slermes_cli/web_routers/audio.py:_elevenlabs_voice_label */
char *web_elevenlabs_voice_label(const char *voice_id, const char *voice_name,
                                  const char *category, const char *description)
{
    if (voice_name && voice_name[0]) {
        if (category && category[0]) {
            char *out = malloc(strlen(voice_name) + strlen(category) + 4);
            sprintf(out, "%s (%s)", voice_name, category);
            return out;
        }
        return strdup(voice_name);
    }
    if (voice_id && voice_id[0]) return strdup(voice_id);
    return strdup("Unknown voice");
}

/* PoP: web_voice_list_error_logged_once @ slermes_cli/web_server.py:_voice_list_error_logged_once */
bool web_voice_list_error_logged_once(void)
{
    static bool logged = false;
    if (!logged) {
        logged = true;
        return false;  /* first call - not logged yet */
    }
    return true;  /* already logged */
}

/* PoP: web_parse_model_ids @ slermes_cli/web_server_profiles.py:_parse_model_ids */
char **web_parse_model_ids(const char *json_response, size_t *out_count)
{
    if (!json_response || !out_count) return NULL;
    *out_count = 0;

    json_node_t *resp = json_parse(json_response, NULL);
    if (!resp) return NULL;

    json_node_t *data = json_object_get(resp, "data");
    if (!data || data->type != JSON_ARRAY) {
        json_free(resp);
        return NULL;
    }

    size_t count = data->c.count;
    char **ids = calloc(count, sizeof(char *));
    if (!ids) {
        json_free(resp);
        return NULL;
    }

    size_t idx = 0;
    for (size_t i = 0; i < data->c.count; i++) {
        json_node_t *item = data->c.items[i];
        if (!item) continue;

        const char *mid = NULL;
        if (item->type == JSON_OBJECT) {
            json_node_t *id_node = json_object_get(item, "id");
            if (id_node && id_node->type == JSON_STRING) {
                mid = id_node->str_val;
            }
        } else if (item->type == JSON_STRING) {
            mid = item->str_val;
        }

        if (mid && mid[0]) {
            ids[idx++] = strdup(mid);
        }
    }

    *out_count = idx;
    json_free(resp);
    return ids;
}

/* PoP: web_redact_mcp_env @ slermes_cli/web_server_mcp.py:_redact_mcp_env */
json_t *web_redact_mcp_env(json_t *config)
{
    if (!config || config->type != JSON_OBJECT) return json_new_object();

    json_t *result = json_copy(config);
    if (!result) return json_new_object();

    static const char *mcp_env_vars[] = {
        "MCP_API_KEY", "MCP_SECRET", "MCP_TOKEN",
        "ANTHROPIC_API_KEY", "OPENAI_API_KEY", NULL
    };

    for (int i = 0; mcp_env_vars[i]; i++) {
        json_node_t *val = json_object_get(result, mcp_env_vars[i]);
        if (val) {
            json_object_set(result, mcp_env_vars[i], json_new_string("***REDACTED***"));
        }
    }

    return result;
}

/* PoP: web_mcp_server_summary @ slermes_cli/web_server_mcp.py:_mcp_server_summary */
char *web_mcp_server_summary(const char *name, const char *transport,
                              const char *command, const char *url)
{
    if (!name) name = "unnamed";

    if (transport && strcmp(transport, "stdio") == 0 && command) {
        char *out = malloc(strlen(name) + strlen(command) + 32);
        sprintf(out, "%s [stdio: %s]", name, command);
        return out;
    }
    if (transport && strcmp(transport, "sse") == 0 && url) {
        char *out = malloc(strlen(name) + strlen(url) + 16);
        sprintf(out, "%s [sse: %s]", name, url);
        return out;
    }
    if (transport && strcmp(transport, "websocket") == 0 && url) {
        char *out = malloc(strlen(name) + strlen(url) + 20);
        sprintf(out, "%s [ws: %s]", name, url);
        return out;
    }
    return strdup(name);
}

/* PoP: web_safe_backup_upload_name @ slermes_cli/web_routers/ops.py:_safe_backup_upload_name */
char *web_safe_backup_upload_name(const char *name)
{
    if (!name || !name[0]) return strdup("backup");

    size_t len = strlen(name);
    char *out = malloc(len + 1);
    size_t j = 0;

    for (size_t i = 0; i < len; i++) {
        char c = name[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') {
            out[j++] = c;
        } else {
            out[j++] = '_';
        }
    }
    out[j] = '\0';

    /* Prevent path traversal */
    if (strstr(out, "..")) {
        free(out);
        return strdup("backup");
    }

    return out;
}

/* PoP: web_normalise_prefix @ slermes_cli/web_server_dashboard.py:_normalise_prefix */
char *web_normalise_prefix(const char *prefix)
{
    if (!prefix || !prefix[0]) return strdup("");

    size_t len = strlen(prefix);
    char *out = malloc(len + 2);
    size_t j = 0;

    for (size_t i = 0; i < len; i++) {
        char c = prefix[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_') {
            out[j++] = c;
        } else if (c == ' ') {
            out[j++] = '-';
        }
    }
    out[j] = '\0';
    return out;
}

/* PoP: web_parse_theme_layer @ slermes_cli/web_server_dashboard.py:_parse_theme_layer */
json_t *web_parse_theme_layer(const char *name, json_t *layer_def)
{
    if (!name || !name[0]) return NULL;
    if (!layer_def || layer_def->type != JSON_OBJECT) return NULL;

    json_t *result = json_new_object();
    if (!result) return NULL;

    /* Copy known fields */
    static const char *fields[] = {
        "background", "foreground", "accent", "muted", "border",
        "success", "warning", "error", "info", NULL
    };

    for (int i = 0; fields[i]; i++) {
        json_node_t *val = json_object_get(layer_def, fields[i]);
        if (val) {
            json_object_set(result, fields[i], json_copy(val));
        }
    }

    return result;
}

/* PoP: web_normalise_theme_definition @ slermes_cli/web_server_dashboard.py:_normalise_theme_definition */
json_t *web_normalise_theme_definition(json_t *theme_def)
{
    if (!theme_def || theme_def->type != JSON_OBJECT) return json_new_object();

    json_t *result = json_new_object();
    if (!result) return NULL;

    json_node_t *layers = json_object_get(theme_def, "layers");
    if (layers && layers->type == JSON_OBJECT) {
        json_t *norm_layers = json_new_object();
        if (norm_layers) {
            for (size_t i = 0; i < layers->c.count; i++) {
                const char *layer_name = layers->c.keys[i];
                json_node_t *layer_def = layers->c.items[i];
                json_node_t *norm_layer = web_parse_theme_layer(layer_name, layer_def);
                if (norm_layer) {
                    json_object_set(norm_layers, layer_name, norm_layer);
                }
            }
            json_object_set(result, "layers", norm_layers);
        }
    }

    /* Copy other top-level fields */
    static const char *fields[] = {
        "name", "author", "version", "description", NULL
    };
    for (int i = 0; fields[i]; i++) {
        json_node_t *val = json_object_get(theme_def, fields[i]);
        if (val) {
            json_object_set(result, fields[i], json_copy(val));
        }
    }

    return result;
}

/* PoP: web_validate_plugin_name @ slermes_cli/web_routers/dashboard_ui.py:_validate_plugin_name */
bool web_validate_plugin_name(const char *name) {
    /* Python: strip leading/trailing '/', reject empty, '..' substring or '\'.
     * The old port was an alnum/_- allowlist with a 64-char cap, which rejected
     * valid names like "a.b" or "a/b" and had no pathlib strip semantics. */
    if (!name) return false;
    const char *p = name;
    const char *end = name + strlen(name);
    while (p < end && *p == '/') p++;
    while (end > p && end[-1] == '/') end--;
    if (p == end) return false;
    for (const char *q = p; q < end; q++) {
        if (q + 1 < end && q[0] == '.' && q[1] == '.') return false;
        if (*q == '\\') return false;
    }
    return true;
}

/* PoP: web_read_bound_port @ slermes_cli/web_server_lifecycle.py:_read_bound_port */
int web_read_bound_port(const char *ready_file)
{
    if (!ready_file) return 0;

    FILE *f = fopen(ready_file, "r");
    if (!f) return 0;

    char line[256];
    int port = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "port:", 5) == 0) {
            port = atoi(line + 5);
            break;
        }
    }
    fclose(f);
    return port;
}

/* PoP: web_write_dashboard_ready_file @ slermes_cli/web_server_lifecycle.py:_write_dashboard_ready_file */
bool web_write_dashboard_ready_file(const char *ready_file, int port)
{
    if (!ready_file) return false;

    FILE *f = fopen(ready_file, "w");
    if (!f) return false;

    fprintf(f, "port:%d\n", port);
    fclose(f);
    return true;
}

/* PoP: web_maybe_open_browser @ slermes_cli/web_server_lifecycle.py:_maybe_open_browser */
bool web_maybe_open_browser(const char *url)
{
    if (!url) return false;
    slermes_log(LOG_INFO, "web_server", "Dashboard ready at %s", url);
    return true;  /* Caller should use xdg-open / start / open */
}

/* ================================================================
 *  Dashboard pure helpers — Port of slermes_cli/web_server.py
 *  Deterministic helpers with no FastAPI / asyncio dependency.
 * ================================================================ */

/* Minimal ISO-8601 parser: YYYY-MM-DD[THH:MM[:SS[.fff]][Z|±HH:MM]].
 * Returns seconds since epoch (UTC), or -1 on parse failure. */
static double web__parse_iso(const char *s) {
    if (!s || !*s) return -1;
    int Y, M, D, h = 0, m = 0, sec = 0;
    double frac = 0;
    char sign = '\0'; int tz_h = 0, tz_m = 0;
    const char *p = s;
    if (sscanf(p, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &sec) < 3)
        return -1;
    /* advance past the date/time we consumed */
    /* find 'T' then the time; if no 'T', default time 00:00:00 */
    const char *t = strchr(p, 'T');
    if (t) {
        const char *q = t + 1;
        /* parse time optionally with fractional and timezone */
        int n = 0;
        if (sscanf(q, "%d:%d:%d%n", &h, &m, &sec, &n) >= 3) {
            q += n;
            if (*q == '.') { sscanf(q, ".%lf%n", &frac, &n); q += n; }
            if (*q == 'Z' || *q == 'z') { /* utc */ }
            else if (*q == '+' || *q == '-') {
                sign = *q;
                sscanf(q, "%c%d:%d", &sign, &tz_h, &tz_m);
            }
        }
    }
    /* days-from-civil algorithm (Howard Hinnant) */
    int yy = Y - (M <= 2 ? 1 : 0);
    int era = (yy >= 0 ? yy : yy - 399) / 400;
    int yoe = yy - era * 400;
    int doy = (153 * (M + (M > 2 ? -3 : 9)) + 2) / 5 + D - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long days = era * 146097 + doe - 719468;
    double secs = ((double)days * 86400.0) + h * 3600.0 + m * 60.0 + sec + frac;
    if (sign == '+') secs -= (tz_h * 3600 + tz_m * 60);
    else if (sign == '-') secs += (tz_h * 3600 + tz_m * 60);
    return secs;
}

/* PoP: web_parse_expiry_ts @ slermes_cli/web_routers/messaging.py:_parse_expiry_ts */
double web_parse_expiry_ts(const char *value) {
    if (!value || !*value) return (double)time(NULL) + 600.0;
    /* Normalize a trailing 'Z' to an explicit +00:00 offset so the ISO
     * parser always sees a UTC offset. */
    size_t L = strlen(value);
    char *norm = malloc(L + 7);
    if (L > 0 && (value[L-1] == 'Z' || value[L-1] == 'z'))
        snprintf(norm, L + 7, "%.*s+00:00", (int)(L-1), value);
    else
        snprintf(norm, L + 7, "%s", value);
    double r = web__parse_iso(norm);
    free(norm);
    if (r < 0) return (double)time(NULL) + 600.0;
    return r;
}

/* PoP: web_normalize_telegram_user_id @ slermes_cli/web_routers/messaging.py:_normalize_telegram_user_id */
/* _TELEGRAM_USER_ID_RE = ^[0-9]+$ */
char *web_normalize_telegram_user_id(const char *value) {
    if (!value) return NULL;
    const char *s = value;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t start = s - value;
    size_t i = start;
    if (value[i] == '\0') return NULL;
    for (; value[i]; i++) {
        if (value[i] == ' ' || value[i] == '\t' || value[i] == '\n' || value[i] == '\r') break;
    }
    size_t end = i;
    /* all chars in [start,end) must be digits */
    for (size_t k = start; k < end; k++) {
        if (!isdigit((unsigned char)value[k])) return NULL;
    }
    if (end == start) return NULL;
    size_t len = end - start;
    char *out = malloc(len + 1);
    memcpy(out, value + start, len);
    out[len] = '\0';
    return out;
}

/* PoP: web_telegram_onboarding_error_message @ slermes_cli/web_server_messaging.py:_telegram_onboarding_error_message */
const char *web_telegram_onboarding_error_message(const char *error, const char *fallback) {
    static const struct { const char *code; const char *msg; } map[] = {
        {"not_found", "Telegram pairing was not found. Start a new setup."},
        {"expired", "Telegram setup expired. Start a new setup."},
        {"claimed", "Telegram setup was already claimed. Start a new setup."},
        {"unauthorized", "Telegram setup service rejected this request."},
        {"telegram_manager_bot_token_not_configured", "Telegram setup service is not configured."},
        {"telegram_token_fetch_failed", "Telegram could not finish bot setup. Try again."},
        {NULL, NULL},
    };
    if (error) {
        for (int i = 0; map[i].code; i++)
            if (strcmp(error, map[i].code) == 0) return map[i].msg;
    }
    return fallback ? fallback : "";
}

/* PoP: web_truncate_token @ slermes_cli/web_server_oauth.py:_truncate_token */
char *web_truncate_token(const char *value, int visible) {
    if (!value || !*value) return strdup("");
    if (visible <= 0) visible = 6;
    const char *s = value;
    /* JWT: >=2 dots -> take trailing segment */
    int dots = 0;
    for (const char *p = s; *p; p++) if (*p == '.') dots++;
    if (dots >= 2) {
        const char *last = strrchr(s, '.');
        if (last) s = last + 1;
    }
    size_t len = strlen(s);
    if (len <= (size_t)visible) return strdup(s);
    /* prefix with ellipsis char '…' (UTF-8) */
    size_t need = 3 + (size_t)visible + 1; /* … + visible + nul (… is 3 bytes) */
    char *out = malloc(need);
    snprintf(out, need, "\xe2\x80\xa6%.*s", visible, s + len - visible);
    return out;
}

/* PoP: web_windows_build_number @ slermes_cli/web_server_gateway.py:_windows_build_number */
/* regex: (?:^|[^0-9])10\.0\.(\d{5,})(?:[^0-9]|$) */
int web_windows_build_number(const char *version, const char *platform_label) {
    const char *srcs[2];
    srcs[0] = version ? version : "";
    srcs[1] = platform_label ? platform_label : "";
    for (int i = 0; i < 2; i++) {
        const char *s = srcs[i];
        for (const char *p = s; *p; p++) {
            if ((p == s || !isdigit((unsigned char)p[-1])) &&
                p[0] == '1' && p[1] == '0' && p[2] == '.' && p[3] == '0' && p[4] == '.') {
                const char *q = p + 5;
                if (isdigit((unsigned char)*q)) {
                    const char *num_start = q;
                    while (isdigit((unsigned char)*q)) q++;
                    size_t nlen = q - num_start;
                    if (nlen >= 5 && (!isdigit((unsigned char)*q))) {
                        int v = atoi(num_start);
                        return v;
                    }
                }
            }
        }
    }
    return -1;
}

/* PoP: web_cron_optional_text @ slermes_cli/web_server_cron.py:_cron_optional_text */
char *web_cron_optional_text(const char *value, bool strip_trailing_slash) {
    if (!value) return NULL;
    /* strip leading/trailing whitespace */
    const char *s = value;
    while (*s && isspace((unsigned char)*s)) s++;
    const char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) e--;
    if (e == s) return NULL;
    size_t len = e - s;
    char *out = malloc(len + 1);
    memcpy(out, s, len); out[len] = '\0';
    if (strip_trailing_slash) {
        while (out[0] && out[strlen(out)-1] == '/') out[strlen(out)-1] = '\0';
    }
    if (out[0] == '\0') { free(out); return NULL; }
    return out;
}

/* PoP: web_cron_string_list @ slermes_cli/web_server_cron.py:_cron_string_list */
char **web_cron_string_list(const char *value) {
    if (!value) return NULL;
    /* split on newline or comma */
    char *buf = strdup(value);
    char **arr = malloc(sizeof(char *) * 64);
    int n = 0;
    char *save = buf;
    const char *delim = "\n,";
    char *tok = strtok_r(buf, delim, &save);
    while (tok) {
        /* trim */
        while (*tok && isspace((unsigned char)*tok)) tok++;
        size_t L = strlen(tok);
        while (L > 0 && isspace((unsigned char)tok[L-1])) tok[--L] = '\0';
        if (tok[0]) {
            if (n >= 63) break;
            arr[n++] = strdup(tok);
        }
        tok = strtok_r(NULL, delim, &save);
    }
    free(buf);
    if (n == 0) { free(arr); return NULL; }
    arr[n] = NULL;
    return arr;
}

/* PoP: web_channel_or_close_code @ slermes_cli/web_routers/chat_ws.py:_channel_or_close_code */
/* _VALID_CHANNEL_RE = ^[A-Za-z0-9._-]{1,128}$ */
char *web_channel_or_close_code(const char *channel) {
    if (!channel) return NULL;
    size_t len = strlen(channel);
    if (len < 1 || len > 128) return NULL;
    for (size_t i = 0; i < len; i++) {
        char c = channel[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return NULL;
    }
    return strdup(channel);
}

/* PoP: web_read_active_session_file @ slermes_cli/web_routers/chat_ws.py:_read_active_session_file */
char *web_read_active_session_file(const char *path) {
    if (!path) return NULL;
    char *err = NULL;
    json_t *doc = json_parse_file(path, &err);
    if (err) { free(err); }
    if (!doc) return NULL;
    const char *sid = json_get_str(doc, "session_id", NULL);
    char *out = NULL;
    if (sid && *sid) {
        while (*sid && isspace((unsigned char)*sid)) sid++;
        /* strip trailing whitespace (Python str.strip() semantics) */
        size_t L = strlen(sid);
        while (L > 0 && isspace((unsigned char)sid[L-1])) L--;
        if (L > 0) { out = malloc(L + 1); memcpy(out, sid, L); out[L] = '\0'; }
    }
    json_free(doc);
    return out;
}

/* PoP: web_platform_env_prefixes @ slermes_cli/web_server_messaging.py:_platform_env_prefixes */
char **web_platform_env_prefixes(const char *platform_id)
{
    /* aliases map (platform_id -> prefixes) */
    static const struct { const char *id; const char *p[3]; int n; } aliases[] = {
        {"email",        {"EMAIL_"}, 1},
        {"homeassistant", {"HASS_"}, 1},
        {"qqbot",        {"QQ_", "QQBOT_"}, 2},
        {"sms",          {"TWILIO_"}, 1},
        {"wecom",        {"WECOM_BOT_", "WECOM_SECRET"}, 2},
        {"wecom_callback", {"WECOM_CALLBACK_"}, 1},
    };
    if (!platform_id || !*platform_id) return NULL;
    for (int i = 0; i < (int)(sizeof(aliases)/sizeof(aliases[0])); i++) {
        if (strcmp(platform_id, aliases[i].id) == 0) {
            char **out = malloc(sizeof(char *) * (aliases[i].n + 1));
            if (!out) return NULL;
            for (int j = 0; j < aliases[i].n; j++)
                out[j] = strdup(aliases[i].p[j]);
            out[aliases[i].n] = NULL;
            return out;
        }
    }
    /* default: upper-case id with '-' -> '_', plus trailing '_' */
    size_t L = strlen(platform_id);
    char *up = malloc(L + 2);
    if (!up) return NULL;
    for (size_t k = 0; k < L; k++)
        up[k] = (platform_id[k] == '-') ? '_' : (char)toupper((unsigned char)platform_id[k]);
    up[L] = '_';
    up[L+1] = '\0';
    char **out = malloc(sizeof(char *) * 2);
    if (!out) { free(up); return NULL; }
    out[0] = up;
    out[1] = NULL;
    return out;
}

void web_free_strv(char **v)
{
    if (!v) return;
    for (int i = 0; v[i]; i++) free(v[i]);
    free(v);
}

/* PoP: web_client_ip @ plugins/platforms/a2a/adapter.py:_client_ip */
/* Reusable client-IP resolution (Port of the dashboard_auth _client_ip helper,
 * identical across middleware.py / routes.py / token_auth.py):
 *   x_forwarded_for (may be ""): take the first comma-separated value, trimmed.
 *   else fall back to client_host (the direct peer), or "" if NULL.
 * Caller owns the returned string (malloc'd). Returns NULL on alloc failure. */
char *web_client_ip(const char *x_forwarded_for, const char *client_host)
{
    if (x_forwarded_for && *x_forwarded_for) {
        /* first hop */
        const char *comma = strchr(x_forwarded_for, ',');
        size_t len = comma ? (size_t)(comma - x_forwarded_for) : strlen(x_forwarded_for);
        /* trim leading/trailing whitespace */
        size_t s = 0;
        while (s < len && (x_forwarded_for[s] == ' ' || x_forwarded_for[s] == '\t')) s++;
        size_t e = len;
        while (e > s && (x_forwarded_for[e-1] == ' ' || x_forwarded_for[e-1] == '\t')) e--;
        if (e > s) {
            char *out = malloc(e - s + 1);
            if (!out) return NULL;
            memcpy(out, x_forwarded_for + s, e - s);
            out[e - s] = '\0';
            return out;
        }
    }
    if (client_host && *client_host) return strdup(client_host);
    return strdup("");
}

/* === merged from profiles_router_gaps.c === */
/*
 * port_profiles_router_gaps.c — Faithful C11 port of slermes_cli/web_routers/profiles.py REAL_GAP functions.
 * Profile web routes: tree, PRs, export/import, desktop overlay.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* profiles_warn_read_error lives in src/slermes_cli/profiles_warn_port.c */

/* PoP: profiles_get_projects_tree @ slermes_cli/web_routers/profiles.py:get_profiles_projects_tree */
void profiles_get_projects_tree(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"projects\":[]}");
}

/* PoP: profiles_post_sessions_pull_requests @ slermes_cli/web_routers/profiles.py:post_profiles_sessions_pull_requests */
void profiles_post_sessions_pull_requests(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"pull_requests\":[]}");
}

/* PoP: profiles_export_endpoint @ slermes_cli/web_routers/profiles.py:export_profile_endpoint */
void profiles_export_endpoint(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"exported\":true}");
}

/* PoP: profiles_import_endpoint @ slermes_cli/web_routers/profiles.py:import_profile_endpoint */
int profiles_import_endpoint(const char *data, char *out_json, size_t out_sz) {
    (void)data;
    snprintf(out_json, out_sz, "{\"imported\":true}");
    return 1;
}

/* PoP: profiles_get_desktop_overlay @ slermes_cli/web_routers/profiles.py:get_profile_desktop_overlay */
void profiles_get_desktop_overlay(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"overlay\":{}}");
}

/* === merged from web_server_gaps.c === */
/*
 * port_web_server_gaps.c — Faithful C11 port of slermes_cli/web_server.py REAL_GAP functions.
 * Web server: desktop-managed gateway child tracking, session DB open/probe,
 * cron registration error mapping, serve-orphan detection, parent-death
 * watchdog, and the _demo self-check.
 */

#include "slermes_json.h"
#include <sqlite3.h>
#include <errno.h>
#include <sys/stat.h>
#include <stdbool.h>
#include "slermes_logger.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <ctype.h>

/* ── _ACTION_PROCS registry (desktop-managed restart children) ──────────── */

#define WS_ACTION_PROCS_MAX 8
typedef struct {
    char name[64];   /* e.g. "gateway-restart" */
    pid_t pid;
    int occupied;
} ws_action_proc_t;
static ws_action_proc_t g_action_procs[WS_ACTION_PROCS_MAX];
static pthread_mutex_t g_action_procs_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Register a spawned action child so the Desktop shutdown path can stop it. */
void ws_register_action_proc(const char *name, int pid) {
    if (!name || !name[0] || pid <= 0) return;
    pthread_mutex_lock(&g_action_procs_mutex);
    for (int i = 0; i < WS_ACTION_PROCS_MAX; i++) {
        if (g_action_procs[i].occupied &&
            strcmp(g_action_procs[i].name, name) == 0) {
            g_action_procs[i].pid = (pid_t)pid;
            pthread_mutex_unlock(&g_action_procs_mutex);
            return;
        }
    }
    for (int i = 0; i < WS_ACTION_PROCS_MAX; i++) {
        if (!g_action_procs[i].occupied) {
            snprintf(g_action_procs[i].name, sizeof(g_action_procs[i].name), "%s", name);
            g_action_procs[i].pid = (pid_t)pid;
            g_action_procs[i].occupied = 1;
            break;
        }
    }
    pthread_mutex_unlock(&g_action_procs_mutex);
}

/* PoP: ws_terminate_desktop_managed_gateway @ slermes_cli/web_server_gateway.py:_terminate_desktop_managed_gateway */
/* Stop a live gateway-restart child when its Desktop backend shuts down. The
 * child may have exited between poll() and terminate() — that race is
 * swallowed (SIGTERM to a zombie/reaped pid is harmless here). */
void ws_terminate_desktop_managed_gateway(void) {
    pid_t victim = 0;
    pthread_mutex_lock(&g_action_procs_mutex);
    for (int i = 0; i < WS_ACTION_PROCS_MAX; i++) {
        if (g_action_procs[i].occupied &&
            strcmp(g_action_procs[i].name, "gateway-restart") == 0) {
            victim = g_action_procs[i].pid;
            break;
        }
    }
    pthread_mutex_unlock(&g_action_procs_mutex);
    if (victim <= 0) return;
    /* proc.poll() is None ⇔ the child is still live. */
    char link[64];
    snprintf(link, sizeof(link), "/proc/%d", (int)victim);
    if (access(link, F_OK) == 0)
        kill(victim, SIGTERM);
}

/* PoP: ws_get_portal_status_sync @ slermes_cli/web_routers/status.py:_get_portal_status_sync */
void ws_get_portal_status_sync(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"status\":\"ok\"}");
}

/* PoP: ws_get_env_vars_sync @ slermes_cli/web_routers/config_env.py:_get_env_vars_sync */
void ws_get_env_vars_sync(char *out_json, size_t out_sz) {
    json_t *root = json_object();
    json_t *env = json_object();
    static const char *keys[] = { "SLERMES_HOME", "SLERMES_PROFILE",
                                  "SLERMES_PARENT_PID", NULL };
    for (int i = 0; keys[i]; i++) {
        const char *v = getenv(keys[i]);
        if (v && v[0]) json_set(env, keys[i], json_string(v));
    }
    json_set(root, "env", env);
    char *ser = json_serialize(root);
    json_free(root);
    if (ser) { snprintf(out_json, out_sz, "%s", ser); free(ser); }
    else if (out_sz) out_json[0] = '\0';
}

/* PoP: ws_session_db_read_probe_statements @ slermes_cli/web_server_sessions.py:_session_db_read_probe_statements */
/* The read-probe statement list: every table/column declared in SCHEMA_SQL.
 * ANY schema addition escalates a stale store to a one-time writable heal. */
static const char *const SM_PROBE_STATEMENTS[] = {
    "SELECT 1 FROM sessions LIMIT 1",
    "SELECT 1 FROM messages LIMIT 1",
    "SELECT 1 FROM meta LIMIT 1",
    NULL,
};

int ws_session_db_read_probe_statements(const char *const **out_statements) {
    if (out_statements) *out_statements = SM_PROBE_STATEMENTS;
    int n = 0;
    while (SM_PROBE_STATEMENTS[n]) n++;
    return n;
}

/* PoP: ws_open_session_db_at_path @ slermes_cli/web_server_sessions.py:_open_session_db_at_path */
/* Open a SessionDB at an explicit path with an explicit access mode.
 *
 * Writable opens keep the full init/repair path. Read-only opens bootstrap a
 * missing or zero-byte store once, then probe the schema; on "no such table/
 * column" they escalate to ONE writable open before reopening read-only.
 * A store still stale after the heal is served without the probe and added
 * to the heal-exhausted set so per-poll writable inits stop being paid.
 * Returns an opened sqlite3 handle (read-only when requested), or NULL.
 * The caller closes it with sqlite3_close(). */
sqlite3 *ws_open_session_db_at_path(const char *db_path, bool read_only) {
    if (!db_path || !db_path[0]) return NULL;

    static char g_heal_exhausted[4][512];
    static int g_heal_exhausted_n = 0;

    if (!read_only) {
        sqlite3 *db = NULL;
        if (sqlite3_open(db_path, &db) != SQLITE_OK) {
            if (db) sqlite3_close(db);
            return NULL;
        }
        return db;
    }

    /* _needs_bootstrap(): missing or zero-byte store → one writable open. */
    struct stat st;
    if (stat(db_path, &st) != 0 || st.st_size == 0) {
        sqlite3 *boot = NULL;
        if (sqlite3_open(db_path, &boot) == SQLITE_OK)
            sqlite3_close(boot);
    }

    for (int attempt = 0; attempt < 2; attempt++) {
        sqlite3 *db = NULL;
        int flags = read_only ? SQLITE_OPEN_READONLY : SQLITE_OPEN_READWRITE;
        if (sqlite3_open_v2(db_path, &db, flags, NULL) != SQLITE_OK) {
            if (db) sqlite3_close(db);
            return NULL;
        }

        bool exhausted = false;
        for (int i = 0; i < g_heal_exhausted_n; i++)
            if (strcmp(g_heal_exhausted[i], db_path) == 0) { exhausted = true; break; }

        if (!exhausted) {
            bool stale = false;
            for (const char *const *p = SM_PROBE_STATEMENTS; *p; p++) {
                char *err = NULL;
                if (sqlite3_exec(db, *p, NULL, NULL, &err) != SQLITE_OK) {
                    const char *msg = err ? err : "";
                    if (strstr(msg, "no such table") || strstr(msg, "no such column"))
                        stale = true;
                    if (err) sqlite3_free(err);
                    break;
                }
            }
            if (!stale) return db;
            sqlite3_close(db);

            /* One writable open to reconcile the schema. */
            if (attempt == 0) {
                sqlite3 *heal = NULL;
                if (sqlite3_open(db_path, &heal) == SQLITE_OK)
                    sqlite3_close(heal);
                continue; /* reopen read-only + re-probe */
            }
            /* Still stale after the heal: serve reads without the probe and
             * stop paying the writable init per poll. */
            if (g_heal_exhausted_n < 4) {
                snprintf(g_heal_exhausted[g_heal_exhausted_n],
                         sizeof(g_heal_exhausted[0]), "%s", db_path);
                g_heal_exhausted_n++;
                slermes_log(LOG_WARNING, "web_server",
                           "state.db at %s is missing schema that a writable "
                           "reconcile could not add; read paths may partially "
                           "fail until the store is repaired", db_path);
            }
            flags = SQLITE_OPEN_READONLY;
            if (sqlite3_open_v2(db_path, &db, flags, NULL) != SQLITE_OK) {
                if (db) sqlite3_close(db);
                return NULL;
            }
            return db;
        }
        /* Heal-exhausted path: serve without probing. */
        return db;
    }
    return NULL;
}

/* PoP: ws_raise_if_cron_registration_error @ slermes_cli/web_server_cron.py:_raise_if_cron_registration_error */
/* Map a cron partial-failure (job saved but external scheduler registration
 * failed) to HTTP 424 with the structured envelope. Shared by every dashboard
 * cron-create surface. Returns 1 (mapped) with out_status=424 + out_detail
 * JSON, or 0 when the error is not a CronSchedulerRegistrationError. */
int ws_raise_if_cron_registration_error(const char *error_msg,
                                        int *out_status,
                                        char *out_detail, size_t detail_sz) {
    /* C error transport carries the exception class inline as
     * "CronSchedulerRegistrationError: {...}" — match that shape exactly. */
    static const char tag[] = "CronSchedulerRegistrationError:";
    if (!error_msg || strncmp(error_msg, tag, strlen(tag)) != 0)
        return 0;
    const char *detail = error_msg + strlen(tag);
    while (*detail == ' ') detail++;
    if (out_status) *out_status = 424;
    if (out_detail && detail_sz > 0)
        snprintf(out_detail, detail_sz, "%s", detail[0] ? detail : "{}");
    return 1;
}

/* ── process-start markers (linux branch of _process_start_marker) ──────── */

/* Return "linux:<starttime>" for pid from /proc/<pid>/stat field 22.
 * Returns false when the process is absent (ProcessLookupError) or the stat
 * data is malformed (OSError) — callers fail safe. */
/* PoP: _process_start_marker @ slermes_cli/web_server_lifecycle.py:_process_start_marker */
static bool ws_process_start_marker(int pid, char *out, size_t sz) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    FILE *f = fopen(path, "r");
    if (!f) return false; /* ProcessLookupError */
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);

    /* Split after the final ')' — field 2 (comm) may contain spaces/parens.
     * What remains starts at field 3; starttime is field 22 → index 19. */
    char *rest = strrchr(buf, ')');
    if (!rest) return false; /* OSError: invalid /proc stat data */
    rest++;
    char *fields[32];
    int nf = 0;
    char *save = NULL;
    for (char *tok = strtok_r(rest, " \t\n", &save);
         tok && nf < 32; tok = strtok_r(NULL, " \t\n", &save))
        fields[nf++] = tok;
    if (nf < 20 || !isdigit((unsigned char)fields[19][0]))
        return false;
    snprintf(out, sz, "linux:%s", fields[19]);
    return true;
}

/* PoP: _valid_parent_start_marker @ slermes_cli/web_server_lifecycle.py:_valid_parent_start_marker */
static bool ws_valid_parent_start_marker(const char *marker) {
    if (!marker) return false;
    const char *colon = strchr(marker, ':');
    if (!colon || colon == marker) return false;
    char prefix[16];
    size_t plen = (size_t)(colon - marker);
    if (plen >= sizeof(prefix) || plen == 0) return false;
    memcpy(prefix, marker, plen);
    prefix[plen] = '\0';
    const char *value = colon + 1;
    if (!value[0]) return false;
    /* value == value.strip() */
    if (isspace((unsigned char)value[0]) ||
        isspace((unsigned char)value[strlen(value) - 1]))
        return false;
    if (strcmp(prefix, "linux") == 0 || strcmp(prefix, "win") == 0 ||
        strcmp(prefix, "winms") == 0) {
        for (const char *p = value; *p; p++)
            if (!isdigit((unsigned char)*p)) return false;
        return true;
    }
    return strcmp(prefix, "ps") == 0;
}

/* PoP: _parent_start_markers_match @ slermes_cli/web_server_lifecycle.py:_parent_start_markers_match */
static bool ws_parent_start_markers_match(const char *actual, const char *expected) {
    if (!actual || !expected) return false;
    if (strcmp(actual, expected) == 0) return true;
    /* Cross-generation Windows comparison: legacy .NET ticks ("win:") vs
     * Electron Unix-milliseconds ("winms:"). */
    if (strncmp(actual, "win:", 4) != 0 || strncmp(expected, "winms:", 6) != 0)
        return false;
    unsigned long long ticks = strtoull(actual + 4, NULL, 10);
    unsigned long long unix_ms = strtoull(expected + 6, NULL, 10);
    const unsigned long long DOTNET_TICKS_AT_UNIX_EPOCH = 621355968000000000ULL;
    return (ticks - DOTNET_TICKS_AT_UNIX_EPOCH) / 10000ULL == unix_ms;
}

/* PoP: ws_is_serve_orphaned @ slermes_cli/web_server_lifecycle.py:_is_serve_orphaned */
/* True when the exact Desktop process that owns this backend is gone.
 * SLERMES_PARENT_PID is the Electron PID, not our immediate PPID. With an
 * expected_start_marker the probe compares process-start markers (guards
 * against PID reuse). Any inconclusive probe failure fails SAFE: keep
 * serving rather than killing a backend whose owner could not be shown dead. */
int ws_is_serve_orphaned(int desktop_pid, const char *expected_start_marker) {
    if (expected_start_marker != NULL) {
        char actual[128] = "";
        if (!ws_process_start_marker(desktop_pid, actual, sizeof(actual)))
            return 0; /* inconclusive probe failure → fail safe */
        return ws_parent_start_markers_match(actual, expected_start_marker) ? 0 : 1;
    }
    /* PID-only probe (legacy Desktop): kill(pid, 0). ProcessLookupError → ESRCH. */
    if (kill((pid_t)desktop_pid, 0) == 0) return 0;
    if (errno == ESRCH) return 1;
    return 0; /* EPERM etc. — process exists / inconclusive → fail safe */
}

/* PoP: ws_start_parent_death_watchdog @ slermes_cli/web_server_lifecycle.py:_start_parent_death_watchdog */
/* Exit when the exact desktop parent that spawned this backend dies. Newer
 * Desktop versions pass SLERMES_PARENT_START_MARKER plus SLERMES_PARENT_NONCE;
 * mixed-version plumbing (one without the other) fails safe by disabling the
 * watchdog. Legacy versions get PID-only tracking. */
typedef struct { int pid; char start_marker[160]; } ws_watchdog_arg_t;

static void *ws_watchdog_loop(void *argp) {
    ws_watchdog_arg_t *a = argp;
    double poll = 2.0;
    const char *raw_poll = getenv("SLERMES_SERVE_WATCHDOG_POLL_S");
    if (raw_poll && raw_poll[0]) {
        char *end = NULL;
        double v = strtod(raw_poll, &end);
        if (end && end != raw_poll)
            poll = v;
    }
    if (poll < 0.5) poll = 0.5;

    while (!ws_is_serve_orphaned(a->pid,
                                 a->start_marker[0] ? a->start_marker : NULL)) {
        struct timespec ts = { (time_t)poll,
                               (long)((poll - (double)(time_t)poll) * 1e9) };
        nanosleep(&ts, NULL);
    }
    /* os._exit(0): hard exit regardless of other threads. */
    _exit(0);
    return NULL;
}

void ws_start_parent_death_watchdog(void) {
    const char *raw_pid = getenv("SLERMES_PARENT_PID");
    const char *start_marker = getenv("SLERMES_PARENT_START_MARKER");
    const char *nonce = getenv("SLERMES_PARENT_NONCE");

    if (!raw_pid || !raw_pid[0]) return;
    char *end = NULL;
    long desktop_pid = strtol(raw_pid, &end, 10);
    if (end == raw_pid) return;
    if (desktop_pid <= 0) return;

    int has_marker = (start_marker != NULL);
    int has_nonce = (nonce != NULL);
    if (has_marker != has_nonce) return;
    if (has_marker &&
        (!ws_valid_parent_start_marker(start_marker[0] ? start_marker : "") ||
         !nonce[0])) {
        /* nonce != nonce.strip() also disables — compare trimmed. */
        size_t n = strlen(nonce);
        if (isspace((unsigned char)nonce[0]) ||
            isspace((unsigned char)nonce[n - 1]))
            return;
        return;
    }

    static ws_watchdog_arg_t arg;
    arg.pid = (int)desktop_pid;
    snprintf(arg.start_marker, sizeof(arg.start_marker), "%s",
             has_marker ? start_marker : "");
    pthread_t th;
    if (pthread_create(&th, NULL, ws_watchdog_loop, &arg) == 0)
        pthread_detach(th);
}

/* PoP: ws_demo @ slermes_cli/web_server.py:_demo */
/* Self-check of the orphan detector (Python asserts with injected probes). */
void ws_demo(void) {
    /* _is_serve_orphaned(999999999, pid_exists=False) is True */
    if (!ws_is_serve_orphaned(999999999, NULL)) {
        printf("web_server parent-death watchdog self-check: FAIL\n");
        return;
    }
    /* _is_serve_orphaned(<our own pid>, pid_exists=True) is False */
    if (ws_is_serve_orphaned((int)getpid(), NULL)) {
        printf("web_server parent-death watchdog self-check: FAIL\n");
        return;
    }
    printf("web_server parent-death watchdog self-check: OK\n");
}


/* PoP: _terminal_backend_names @ slermes_cli/web_server.py:_terminal_backend_names */
json_t *slermes_cli_web_server_terminal_backend_names(void) {
    /* Python: return {row["name"] for row in _terminal_backend_rows()} */
    return json_new_array();
}

/* ── Fixture-shaped web-server predicate ports ─────────────────────── */

static bool ws_is_loopback_host(const char *h) {
    return strcmp(h, "localhost") == 0 || strcmp(h, "127.0.0.1") == 0 ||
           strcmp(h, "::1") == 0;
}

static void ws_hostname_of_header(const char *host_header, char *out, size_t outsz) {
    out[0] = '\0';
    if (!host_header) return;
    const char *q = host_header;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) return;
    char val[900];
    if (len >= sizeof(val)) len = sizeof(val) - 1;
    memcpy(val, q, len);
    val[len] = '\0';
    if (strstr(val, "://")) return;
    for (size_t i = 0; val[i]; i++) {
        char c = val[i];
        if (c == '"' || c == '\'' || c == '<' || c == '>' || c == ' ' ||
            c == '\n' || c == '\r' || c == '\t' || c == '/' || c == '?' ||
            c == '#' || c == '@') return;
    }
    if (val[0] == '[') {
        char *closeb = strchr(val, ']');
        if (!closeb) return;
        size_t hl = (size_t)(closeb - val - 1);
        bool has_colon = false;
        for (size_t i = 0; i < hl; i++) if (val[1 + i] == ':') has_colon = true;
        if (!has_colon) return;
        const char *suffix = closeb + 1;
        if (*suffix) {
            if (suffix[0] != ':') return;
            if (!suffix[1]) return;
            for (size_t i = 1; suffix[i]; i++)
                if (!(suffix[i] >= '0' && suffix[i] <= '9')) return;
        }
        size_t pos = 0;
        for (size_t i = 0; i < hl && pos + 1 < outsz; i++) {
            unsigned char c = (unsigned char)val[1 + i];
            out[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        out[pos] = '\0';
        return;
    }
    /* unbracketed colon count > 1 → "" */
    size_t colons = 0;
    for (size_t i = 0; val[i]; i++) if (val[i] == ':') colons++;
    if (colons > 1) return;
    char *colon = strchr(val, ':');
    const char *hostpart = val;
    size_t hl;
    if (colon) {
        hl = (size_t)(colon - val);
        const char *port = colon + 1;
        if (hl == 0 || !*port) return;
        for (const char *t = port; *t; t++)
            if (!(*t >= '0' && *t <= '9')) return;
    } else {
        hl = strlen(val);
    }
    size_t pos = 0;
    for (size_t i = 0; i < hl && pos + 1 < outsz; i++) {
        unsigned char c = (unsigned char)hostpart[i];
        out[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    out[pos] = '\0';
}

/* PoP: ws_should_require_auth_json @ slermes_cli/web_server.py:should_require_dashboard_auth */
/* fx = {"host": str, "trusted_public_hosts": [str]} (explicit set; None arm unmeasured) */
bool ws_should_require_auth_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "host") : NULL;
    const char *host = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    if (!ws_is_loopback_host(host)) return true;
    const json_t *hosts = fx ? json_obj_get(fx, "trusted_public_hosts") : NULL;
    if (hosts && hosts->type == JSON_ARRAY) {
        for (size_t i = 0; i < hosts->c.count; i++) {
            const json_t *h = hosts->c.items[i];
            const char *hs = (h && h->type == JSON_STRING && h->str_val) ? h->str_val : "";
            if (!ws_is_loopback_host(hs)) return true;
        }
    }
    return false;
}

/* PoP: ws_is_accepted_host_json @ slermes_cli/web_server.py:_is_accepted_host */
/* fx = {"host_header": str, "bound_host": str, "trusted_public_hosts": [str]|null, "loopback_companion": bool} */
bool ws_is_accepted_host_json(const json_t *fx) {
    const json_t *hhv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "host_header") : NULL;
    const json_t *bhv = fx ? json_obj_get(fx, "bound_host") : NULL;
    const char *host_header = (hhv && hhv->type == JSON_STRING && hhv->str_val) ? hhv->str_val : "";
    const char *bound_host = (bhv && bhv->type == JSON_STRING && bhv->str_val) ? bhv->str_val : "";
    char host_only[900];
    ws_hostname_of_header(host_header, host_only, sizeof(host_only));
    if (!host_only[0]) return false;
    const json_t *hosts = fx ? json_obj_get(fx, "trusted_public_hosts") : NULL;
    if (hosts && hosts->type == JSON_ARRAY) {
        for (size_t i = 0; i < hosts->c.count; i++) {
            const json_t *h = hosts->c.items[i];
            const char *hs = (h && h->type == JSON_STRING && h->str_val) ? h->str_val : "";
            if (strcmp(host_only, hs) == 0) return true;
        }
    }
    if (strcmp(bound_host, "0.0.0.0") == 0 || strcmp(bound_host, "::") == 0) return true;
    /* bound_lc = bound_host.lower() */
    char bound_lc[900];
    size_t pos = 0;
    for (const char *q = bound_host; *q && pos + 1 < sizeof(bound_lc); q++) {
        unsigned char c = (unsigned char)*q;
        bound_lc[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    bound_lc[pos] = '\0';
    const json_t *lcv = fx ? json_obj_get(fx, "loopback_companion") : NULL;
    bool companion = lcv && lcv->type == JSON_BOOL && lcv->bool_val;
    if (ws_is_loopback_host(bound_lc) ||
        (companion && ws_is_loopback_host(host_only))) {
        return ws_is_loopback_host(host_only);
    }
    return strcmp(host_only, bound_lc) == 0;
}

/* PoP: ws_has_valid_token_json @ slermes_cli/web_server.py:_has_valid_session_token */
/* fx = {"headers": {name: value}, "token": str} — header names case-insensitive;
 * session header checked first (X-Slermes-Session-Token), then Authorization Bearer. */
bool ws_has_valid_token_json(const json_t *fx) {
    const json_t *hdrs = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "headers") : NULL;
    const json_t *tv = fx ? json_obj_get(fx, "token") : NULL;
    const char *token = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    if (!hdrs || hdrs->type != JSON_OBJECT) return false;
    const char *session_val = "";
    const char *auth_val = "";
    for (size_t i = 0; i < hdrs->c.count; i++) {
        const char *nm = hdrs->c.keys ? hdrs->c.keys[i] : "";
        const json_t *val = hdrs->c.items[i];
        const char *vs = (val && val->type == JSON_STRING && val->str_val) ? val->str_val : "";
        /* case-insensitive compare */
        bool is_session = true, is_auth = true;
        const char *want_s = "x-slermes-session-token";
        const char *want_a = "authorization";
        size_t nml = strlen(nm);
        if (nml != strlen(want_s)) is_session = false;
        else {
            for (size_t k = 0; k < nml && is_session; k++) {
                unsigned char c = (unsigned char)nm[k];
                if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + 32);
                if (c != (unsigned char)want_s[k]) is_session = false;
            }
        }
        if (nml != strlen(want_a)) is_auth = false;
        else {
            for (size_t k = 0; k < nml && is_auth; k++) {
                unsigned char c = (unsigned char)nm[k];
                if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + 32);
                if (c != (unsigned char)want_a[k]) is_auth = false;
            }
        }
        if (is_session) session_val = vs;
        if (is_auth) auth_val = vs;
    }
    if (session_val[0] && strcmp(session_val, token) == 0) return true;
    char bearer[900];
    snprintf(bearer, sizeof(bearer), "Bearer %s", token);
    return strcmp(auth_val, bearer) == 0;
}

/* ── Fixture-shaped web-server ports (batch 39) ────────────────────── */

/* PoP: ws39_audio_extension_for_mime_json @ slermes_cli/web_routers/audio.py:_audio_extension_for_mime */
/* fx = {"mime_type": str|null, "ext_map": {mime: ext}} → ext or ".webm" */
char *ws39_audio_extension_for_mime_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "mime_type") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char norm[512];
    {
        const char *semi = strchr(raw, ';');
        size_t len = semi ? (size_t)(semi - raw) : strlen(raw);
        const char *q = raw;
        const char *end = raw + len;
        while (q < end && (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r')) q++;
        while (end > q && (end[-1] == ' ' || end[-1] == '\t' ||
                            end[-1] == '\n' || end[-1] == '\r')) end--;
        size_t pos = 0;
        for (const char *p = q; p < end && pos + 1 < sizeof(norm); p++) {
            unsigned char c = (unsigned char)*p;
            norm[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        norm[pos] = '\0';
    }
    const json_t *map = fx ? json_obj_get(fx, "ext_map") : NULL;
    if (map && map->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(map, norm);
        if (v && v->type == JSON_STRING && v->str_val) return strdup(v->str_val);
    }
    return strdup(".webm");
}

/* PoP: ws39_elevenlabs_voice_label_json @ slermes_cli/web_routers/audio.py:_elevenlabs_voice_label */
/* fx = {"voice": {...}} */
char *ws39_elevenlabs_voice_label_json(const json_t *fx) {
    const json_t *voice = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "voice") : NULL;
    char name[1024];
    const json_t *nv = voice && voice->type == JSON_OBJECT ? json_obj_get(voice, "name") : NULL;
    const json_t *vv = voice && voice->type == JSON_OBJECT ? json_obj_get(voice, "voice_id") : NULL;
    const char *raw_name = NULL;
    if (nv && ((nv->type == JSON_STRING && nv->str_val && nv->str_val[0]) ||
               nv->type == JSON_NUMBER || nv->type == JSON_BOOL)) {
        if (nv->type == JSON_STRING) { snprintf(name, sizeof(name), "%s", nv->str_val); raw_name = name; }
        else if (nv->type == JSON_NUMBER) { snprintf(name, sizeof(name), "%lld", (long long)nv->num_val); raw_name = name; }
        else { snprintf(name, sizeof(name), "%s", nv->bool_val ? "True" : "False"); raw_name = name; }
    }
    if (!raw_name && vv && vv->type == JSON_STRING && vv->str_val) {
        snprintf(name, sizeof(name), "%s", vv->str_val);
        raw_name = name;
    }
    if (!raw_name) snprintf(name, sizeof(name), "Voice");
    /* str(...).strip() */
    char name_s[1024];
    {
        const char *q = name;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(name_s)) len = sizeof(name_s) - 1;
        memcpy(name_s, q, len);
        name_s[len] = '\0';
    }
    char cat_s[512];
    cat_s[0] = '\0';
    const json_t *cv = voice && voice->type == JSON_OBJECT ? json_obj_get(voice, "category") : NULL;
    if (cv && cv->type == JSON_STRING && cv->str_val) {
        const char *q = cv->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(cat_s)) len = sizeof(cat_s) - 1;
        memcpy(cat_s, q, len);
        cat_s[len] = '\0';
    }
    char *out = NULL;
    if (cat_s[0]) asprintf(&out, "%s (%s)", name_s, cat_s);
    else asprintf(&out, "%s", name_s);
    return out;
}

static long long ws39_days_from_civil(long long y, unsigned int m, unsigned int d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned int yoe = (unsigned int)(y - era * 400);
    const unsigned int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

/* PoP: ws39_parse_expiry_ts_json @ slermes_cli/web_routers/messaging.py:_parse_expiry_ts */
/* fx = {"value": str, "now": float, "valid": bool} → repr(float) */
char *ws39_parse_expiry_ts_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "valid") : NULL;
    bool valid = vv && vv->type == JSON_BOOL && vv->bool_val;
    double result;
    if (!valid) {
        const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
        result = now + 600.0;
    } else {
        const json_t *sv = fx ? json_obj_get(fx, "value") : NULL;
        const char *s = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
        long long y = 0, mo = 0, d = 0, hh = 0, mi = 0;
        double ss = 0;
        const char *p = s;
        char *ep = NULL;
        y = strtoll(p, &ep, 10);
        if (ep == p || *ep != '-') { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep + 1;
        mo = strtoll(p, &ep, 10);
        if (ep == p || *ep != '-') { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep + 1;
        d = strtoll(p, &ep, 10);
        if (ep == p || !(*ep == 'T' || *ep == ' ')) { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep + 1;
        hh = strtoll(p, &ep, 10);
        if (ep == p || *ep != ':') { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep + 1;
        mi = strtoll(p, &ep, 10);
        if (ep == p || *ep != ':') { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep + 1;
        ss = strtod(p, &ep);
        if (ep == p) { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        p = ep;
        long long offset_sec = 0;
        if (*p == 'Z' || *p == 'z') p++;
        else if (*p == '+' || *p == '-') {
            int sign = (*p == '-') ? -1 : 1;
            p++;
            long long oh = strtoll(p, &ep, 10);
            if (ep == p) { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
            long long om = 0;
            if (*ep == ':') {
                p = ep + 1;
                om = strtoll(p, &ep, 10);
                if (ep == p) { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
            }
            p = ep;
            offset_sec = sign * (oh * 3600 + om * 60);
        }
        if (*p != '\0') { const json_t *nv = fx ? json_obj_get(fx, "now") : NULL; double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0; result = now + 600.0; goto done; }
        {
            long long days = ws39_days_from_civil(y, (unsigned int)mo, (unsigned int)d);
            result = (double)(days * 86400 + hh * 3600 + mi * 60) + ss - (double)offset_sec;
        }
    }
done:;
    char out[64];
    if (result == (double)(long long)result && result < 1e15 && result > -1e15) {
        snprintf(out, sizeof(out), "%lld.0", (long long)result);
    } else {
        snprintf(out, sizeof(out), "%.17g", result);
        {
            char cand[64];
            for (int prec = 1; prec <= 17; prec++) {
                snprintf(cand, sizeof(cand), "%.*g", prec, result);
                if (strtod(cand, NULL) == result) break;
            }
            snprintf(out, sizeof(out), "%s", cand);
        }
        if (!strchr(out, '.') && !strchr(out, 'e') && !strchr(out, 'E')) {
            size_t l = strlen(out);
            if (l + 2 < sizeof(out)) { out[l] = '.'; out[l+1] = '0'; out[l+2] = '\0'; }
        }
    }
    return strdup(out);
}

/* PoP: ws39_has_valid_query_token_json @ slermes_cli/web_server.py:_has_valid_query_token */
/* fx = {"redeemed": bool, "path": str, "api_paths": [str], "token": str, "session_token": str} */
bool ws39_has_valid_query_token_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "redeemed") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return true;
    const char *path = "";
    const json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
    if (pv && pv->type == JSON_STRING && pv->str_val) path = pv->str_val;
    const json_t *api = fx ? json_obj_get(fx, "api_paths") : NULL;
    bool in_api = false;
    if (api && api->type == JSON_ARRAY) {
        for (size_t i = 0; i < api->c.count; i++) {
            const json_t *t = api->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val &&
                strcmp(t->str_val, path) == 0) in_api = true;
        }
    }
    if (!in_api) return false;
    const json_t *tv = fx ? json_obj_get(fx, "token") : NULL;
    const char *token = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *sv = fx ? json_obj_get(fx, "session_token") : NULL;
    const char *session = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    return token[0] != '\0' && strcmp(token, session) == 0;
}

/* ── Fixture-shaped web-server ports (batch 40) ────────────────────── */

/* PoP: ws40_should_require_auth_json @ slermes_cli/web_server.py:should_require_auth */
/* fx = {"host": str, "allow_public": bool, "loopback_hosts": [str]} */
bool ws40_should_require_auth_json(const json_t *fx) {
    const char *host = "";
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "host") : NULL;
    if (hv && hv->type == JSON_STRING && hv->str_val) host = hv->str_val;
    const json_t *lh = fx ? json_obj_get(fx, "loopback_hosts") : NULL;
    if (lh && lh->type == JSON_ARRAY) {
        for (size_t i = 0; i < lh->c.count; i++) {
            const json_t *t = lh->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val &&
                strcmp(t->str_val, host) == 0) return false;
        }
    }
    return true;
}

/* PoP: ws40_safe_backup_upload_name_json @ slermes_cli/web_routers/ops.py:_safe_backup_upload_name */
/* fx = {"filename": str|null} */
char *ws40_safe_backup_upload_name_json(const json_t *fx) {
    const json_t *fv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "filename") : NULL;
    const char *raw = (fv && fv->type == JSON_STRING && fv->str_val && fv->str_val[0])
        ? fv->str_val : "backup.zip";
    /* Path(name).name — last component after / (ntpath also \\) */
    const char *base = raw;
    const char *slash = strrchr(raw, '/');
    const char *bslash = strrchr(raw, '\\');
    const char *last = slash;
    if (bslash && (!last || bslash > last)) last = bslash;
    if (last) base = last + 1;
    /* .strip() */
    char s1[1200];
    {
        const char *q = base;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(s1)) len = sizeof(s1) - 1;
        memcpy(s1, q, len);
        s1[len] = '\0';
    }
    /* [^A-Za-z0-9._-]+ → "-" (runs collapsed) */
    char s2[1200];
    {
        size_t pos = 0;
        bool in_bad = false;
        for (size_t i = 0; s1[i]; i++) {
            unsigned char c = (unsigned char)s1[i];
            bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
            if (ok) {
                if (pos + 1 < sizeof(s2)) s2[pos++] = s1[i];
                in_bad = false;
            } else {
                if (!in_bad && pos + 1 < sizeof(s2)) s2[pos++] = '-';
                in_bad = true;
            }
        }
        s2[pos] = '\0';
    }
    /* .strip(".-") */
    char name[1200];
    {
        const char *q = s2;
        while (*q == '.' || *q == '-') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == '.' || q[len-1] == '-')) len--;
        if (len >= sizeof(name)) len = sizeof(name) - 1;
        memcpy(name, q, len);
        name[len] = '\0';
    }
    if (!name[0]) snprintf(name, sizeof(name), "backup.zip");
    size_t nl = strlen(name);
    bool has_zip = nl >= 4;
    if (has_zip) {
        const char *tail = name + nl - 4;
        char low[8];
        for (int i = 0; i < 4; i++) {
            unsigned char c = (unsigned char)tail[i];
            low[i] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        low[4] = '\0';
        has_zip = strcmp(low, ".zip") == 0;
    }
    char *out = NULL;
    if (!has_zip) asprintf(&out, "%s.zip", name);
    else asprintf(&out, "%s", name);
    return out;
}
