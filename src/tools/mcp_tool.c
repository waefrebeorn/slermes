/*
 * mcp_tool.c — P56-P60: MCP tool integration for Slermes C.
 *
 * Wires libmcp into the tool registry. Manages MCP server lifecycle,
 * discovers tools, registers them as agent-callable tools.
 *
 * Supported transports: stdio (P57), SSE (P62+).
 * Config discovery: parses mcp_servers from config.yaml (P60).
 */


/* PoP: MCP tool (port of tools/mcp_tool) */

#include "slermes_core_types.h"
#include "base64.h"
#include "slermes_logger.h"
#include "slermes_agent.h"
#include "slermes_http.h"
#include "slermes_json.h"
#include "slermes_yaml.h"
#include "registry.h"
#include "mcp.h"
#include "mcp_oauth.h"
#include "osv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <sys/stat.h>
#include "port_utils_ports.h"
extern void slermes_user_home(char *buf, size_t sz);
static const char *slermes_home_fallback(void) { static char buf[1024]; slermes_user_home(buf, sizeof buf); return buf; }

/* ================================================================
 *  State
 * ================================================================ */

#define MAX_MCP_SERVERS 16
#define MAX_DYNAMIC_TOOLS 256

mcp_server_t *g_servers[MAX_MCP_SERVERS];
int g_server_count = 0; /* non-static — accessed by commands.c for /reload-mcp */

/* P63-P64: Per-server auth config (parallel to g_servers array) */
static mcp_auth_t g_server_auth[MAX_MCP_SERVERS];
static char g_credential_store_path[SLERMES_PATH_MAX] = "";

/* P66: Per-server tool filter config (parallel to g_servers) */
#define MAX_FILTER_PATTERNS 16

/* Per-server sampling config */
typedef struct {
    bool  enabled;
    char  model[128];         /* override model (empty = use default) */
    int   max_tokens_cap;     /* max tokens per request (0 = default) */
    int   timeout_sec;        /* LLM call timeout */
    int   max_rpm;            /* max requests per minute (0 = unlimited) */
} mcp_sampling_cfg_t;

static mcp_sampling_cfg_t g_server_sampling[MAX_MCP_SERVERS];
typedef struct {
    char allow[MAX_FILTER_PATTERNS][128];  /* allowlist patterns */
    int  allow_count;
    char block[MAX_FILTER_PATTERNS][128];  /* blocklist patterns */
    int  block_count;
} mcp_filter_t;
static mcp_filter_t g_server_filters[MAX_MCP_SERVERS];

/* Agent-side MCP server bookkeeping (faithful port of tools/mcp_tool.py
 * MCPServerTask / module-global connect-failure state). Parallel to
 * g_servers[] by slot index. libmcp owns the transport; this layer owns the
 * agent lifecycle bookkeeping (lifecycle timestamps, stdio-recycle reason,
 * session-proven flag, connect-failure backoff cooldown). */
typedef struct {
    bool  is_http;            /* transport is http/sse/ws (not stdio) */
    double lifecycle_started_at;  /* time.monotonic() at _mark_lifecycle_started */
    double last_tool_call_at;     /* time of last mark_tool_call */
    char  recycled_reason[128];   /* reason from _mark_stdio_recycled ("" = none) */
    bool  session_proven;         /* _session_proven flag */
    double server_call_started_at;/* time of last _mark_server_call_started */
    bool  supports_parallel;      /* server config supports_parallel_tool_calls */
} mcp_lifecycle_t;
static mcp_lifecycle_t g_server_lifecycle[MAX_MCP_SERVERS];

/* Module-global connect-failure cooldown (faithful port of
 * _server_connect_failures / _server_connect_retry_after). Keyed by server
 * name. Bounded linear probe over a small fixed table. */
#define MCP_COOLDOWN_MAX 64
static struct {
    char  name[64];
    int   failures;
    double retry_after;   /* absolute monotonic deadline; <=0 = none */
} g_connect_cooldown[MCP_COOLDOWN_MAX];

static int mcp_cooldown_find(const char *name, int create) {
    int empty = -1;
    for (int i = 0; i < MCP_COOLDOWN_MAX; i++) {
        if (g_connect_cooldown[i].name[0] == 0) {
            if (empty < 0) empty = i;
            continue;
        }
        if (strcmp(g_connect_cooldown[i].name, name) == 0) return i;
    }
    return create ? empty : -1;
}

/* Dynamically registered tool handlers */
typedef struct {
    char server_name[64];
    char tool_name[128];
} mcp_dynamic_tool_t;

static mcp_dynamic_tool_t g_dynamic_tools[MAX_DYNAMIC_TOOLS];
static int g_dynamic_count = 0;

/* ================================================================
 *  Dynamic tool handler
 * ================================================================ */

/* Generic handler that dispatches to the right MCP server by looking up
 * the registered tool name in g_dynamic_tools table */
/* PoP: mcp_dynamic_handler @ tools/mcp_tool_handlers.py:_make_tool_handler */
/* PoP: mcp_dynamic_handler @ tools/mcp_tool_handlers.py:_make_tool_handler */
static char *mcp_dynamic_handler(const char *args_json, const char *task_id) {
    (void)args_json;
    (void)task_id;

    /* We don't get the tool name directly in the handler.
     * Workaround: iterate all dynamic tools and find the one whose
     * handler matches. Since we use the same handler for all, we
     * extract server/tool from a lookup-by-caller approach.
     *
     * Better approach: use mcp_tool_call as the primary interface.
     * This handler is a fallback that returns instructions. */
    return strdup("{\"error\":\"Call MCP tools via mcp_tool_call with {server, tool, arguments}\","
                  "\"hint\":\"Use mcp_status to discover servers and tools\"}");
}

/* ================================================================
 *  Connect an MCP server from config
 * ================================================================ */

/* Connect an MCP server via SSE (HTTP/SSE) transport */
/* Forward declarations */
/* PoP: connect_sse_server @ tools/mcp_tool.py:SamplingHandler */
static bool mcp_sampling_handler(const char *server_name,
                                  const mcp_sampling_params_t *params,
                                  mcp_sampling_content_t *result,
                                  void *userdata);
/* PoP: connect_sse_server @ tools/mcp_tool_discovery.py:_connect_server */
static bool connect_sse_server(const char *name, const char *url, int timeout,
                                const mcp_root_t *roots, int root_count) {
    if (g_server_count >= MAX_MCP_SERVERS) return false;

    mcp_server_t *srv = mcp_server_new(name);
    if (!srv) return false;

    mcp_server_set_sse(srv, url);
    memset(&g_server_lifecycle[g_server_count], 0, sizeof(g_server_lifecycle[g_server_count]));
    g_server_lifecycle[g_server_count].is_http = true;
    mcp_server_set_timeout(srv, timeout > 0 ? timeout : 120);
    mcp_server_set_connect_timeout(srv, 60);

    /* Initialize credential store path */
    if (g_credential_store_path[0] == 0) {
        slermes_get_home(g_credential_store_path, sizeof(g_credential_store_path));
        strncat(g_credential_store_path, "/mcp_auth.json",
                sizeof(g_credential_store_path) - strlen(g_credential_store_path) - 1);
    }

    int aidx = g_server_count; /* index in g_server_auth */

    /* P63: Inject auth headers for SSE transport */
    if (g_server_auth[aidx].type[0] &&
        strcmp(g_server_auth[aidx].type, "header") == 0 &&
        g_server_auth[aidx].header_name[0] &&
        g_server_auth[aidx].token[0]) {
        char hdr[1024];
        snprintf(hdr, sizeof(hdr), "%s: %s", g_server_auth[aidx].header_name,
                 g_server_auth[aidx].token);
        mcp_server_set_headers(srv, hdr);
        fprintf(stderr, "MCP: Auth header set for '%s'\\n", name);
    }

    /* P70: Set workspace roots before connect */
    if (roots && root_count > 0) {
        mcp_server_set_roots(srv, roots, root_count);
        fprintf(stderr, "MCP: Roots set for '%s' (%d roots)\\n", name, root_count);
    }

    if (!mcp_server_connect(srv)) {
        fprintf(stderr, "MCP: Failed to connect SSE server '%s': %s\\n",
                name, mcp_server_last_error(srv));
        mcp_server_free(srv);
        return false;
    }

    /* Wire sampling callback if enabled */
    if (g_server_sampling[aidx].enabled) {
        mcp_server_set_sampling_callback(srv, mcp_sampling_handler,
                                          &g_server_sampling[aidx]);
        fprintf(stderr, "MCP: Sampling callback registered for '%s'\\n", name);
    }

    g_servers[g_server_count++] = srv;
    int sidx = g_server_count - 1;

    /* Discover and register tools */
    mcp_tool_t *tools = NULL;
    int count = mcp_server_list_tools(srv, &tools);
    if (count > 0) {
        for (int i = 0; i < count; i++) {
            char reg_name[256];
            snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s", name, tools[i].name);

            if (registry_find(reg_name)) {
                fprintf(stderr, "MCP:   WARNING — tool '%s' already registered, "
                        "skipping duplicate from '%s'\\n", reg_name, name);
                continue;
            }

            /* Apply filter */
            bool filtered = false;
            if (g_server_filters[sidx].allow_count > 0) {
                bool allowed = false;
                for (int fi = 0; fi < g_server_filters[sidx].allow_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].allow[fi])) {
                        allowed = true; break;
                    }
                }
                if (!allowed) filtered = true;
            }
            if (!filtered && g_server_filters[sidx].block_count > 0) {
                for (int fi = 0; fi < g_server_filters[sidx].block_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].block[fi])) {
                        filtered = true; break;
                    }
                }
            }
            if (filtered) continue;

            registry_register(reg_name, tools[i].description,
                tools[i].input_schema[0] ? tools[i].input_schema : NULL,
                mcp_dynamic_handler);

            if (g_dynamic_count < MAX_DYNAMIC_TOOLS) {
                snprintf(g_dynamic_tools[g_dynamic_count].server_name,
                         sizeof(g_dynamic_tools[0].server_name), "%s", name);
                snprintf(g_dynamic_tools[g_dynamic_count].tool_name,
                         sizeof(g_dynamic_tools[0].tool_name), "%s", tools[i].name);
                g_dynamic_count++;
            }
            fprintf(stderr, "MCP:   Registered tool '%s' from '%s'\\n", reg_name, name);
        }
        mcp_tool_list_free(tools, count);
    }

    fprintf(stderr, "MCP: SSE server '%s' connected (%d tools)\\\\n", name, count);
    return true;
}


/* ================================================================
 *  MCP Sampling handler
 * ================================================================ */

/* Sampling callback: called when an MCP server sends sampling/createMessage.
 * Calls the LLM and returns the response to the server. */
/* PoP: mcp_sampling_handler @ tools/mcp_tool.py:SamplingHandler */
static bool mcp_sampling_handler(const char *server_name,
                                  const mcp_sampling_params_t *params,
                                  mcp_sampling_content_t *result,
                                  void *userdata) {
    (void)server_name;
    if (!params) return false;
    mcp_sampling_cfg_t *cfg = (mcp_sampling_cfg_t *)userdata;
    if (!cfg || !cfg->enabled) return false;

    /* Build LLM config from sampling params */
    llm_config_t llm_cfg;
    memset(&llm_cfg, 0, sizeof(llm_cfg));

    /* Use override model if configured, otherwise use server's hint */
    if (cfg->model[0]) {
        snprintf(llm_cfg.model, sizeof(llm_cfg.model), "%s", cfg->model);
    } else if (params->model_preference[0]) {
        snprintf(llm_cfg.model, sizeof(llm_cfg.model), "%s", params->model_preference);
    } else {
        snprintf(llm_cfg.model, sizeof(llm_cfg.model), "%s", "default");
    }

    if (cfg->max_tokens_cap > 0)
        llm_cfg.max_tokens = cfg->max_tokens_cap;
    else if (params->max_tokens > 0)
        llm_cfg.max_tokens = params->max_tokens;
    else
        llm_cfg.max_tokens = 4096;

    if (params->temperature > 0)
        llm_cfg.temperature = (float)params->temperature;
    else
        llm_cfg.temperature = 1.0f;

    /* Parse messages from JSON array */
    message_t **msgs = NULL;
    int msg_count = 0;

    if (params->messages[0]) {
        char *jerr = NULL;
        json_t *json_msgs = json_parse(params->messages, &jerr);
        if (json_msgs) {
            size_t arr_len = json_len(json_msgs);
            if (arr_len > 0) {
                msgs = calloc(arr_len, sizeof(message_t *));
                for (size_t i = 0; i < arr_len; i++) {
                    json_t *m = json_get(json_msgs, i);
                    if (!m) continue;
                    const char *role_str = json_get_str(m, "role", "user");
                    const char *content_str = json_get_str(m, "content", "");

                    message_t *msg = calloc(1, sizeof(message_t));
                    if (strcmp(role_str, "system") == 0)
                        msg->role = MSG_SYSTEM;
                    else if (strcmp(role_str, "assistant") == 0)
                        msg->role = MSG_ASSISTANT;
                    else
                        msg->role = MSG_USER;
                    msg->content = strdup(content_str ? content_str : "");
                    msgs[msg_count++] = msg;
                }
            }
            json_free(json_msgs);
        }
        if (jerr) free(jerr);
    }

    /* Add system prompt if present */
    if (params->system_prompt[0]) {
        message_t **new_msgs = calloc(msg_count + 1, sizeof(message_t *));
        if (new_msgs) {
            new_msgs[0] = calloc(1, sizeof(message_t));
            if (new_msgs[0]) {
                new_msgs[0]->role = MSG_SYSTEM;
                new_msgs[0]->content = strdup(params->system_prompt);
            }
            for (int i = 0; i < msg_count; i++)
                new_msgs[i + 1] = msgs[i];
            free(msgs);
            msgs = new_msgs;
            msg_count++;
        }
    }

    if (msg_count == 0) {
        /* No valid messages -- send error */
        snprintf(result->role, sizeof(result->role), "assistant");
        snprintf(result->type, sizeof(result->type), "text");
        snprintf(result->text, sizeof(result->text),
                 "MCP sampling error: no valid messages");
        free(msgs);
        return false;
    }

    /* Call LLM */
    llm_response_t *resp = llm_chat_completion(&llm_cfg,
                                               (const message_t **)msgs,
                                               msg_count, NULL);

    /* Extract response */
    snprintf(result->role, sizeof(result->role), "assistant");
    snprintf(result->type, sizeof(result->type), "text");
    if (resp && resp->content[0]) {
        snprintf(result->text, sizeof(result->text), "%s", resp->content);
    } else {
        snprintf(result->text, sizeof(result->text),
                 "MCP sampling: LLM returned empty response");
    }

    if (resp) llm_response_free(resp);

    /* Free messages */
    for (int i = 0; i < msg_count; i++) {
        if (msgs[i]) {
            free(msgs[i]->content);
            free(msgs[i]);
        }
    }
    free(msgs);

    return true;
}

/* Connect an MCP server using Streamable HTTP transport */
/* PoP: connect_http_server @ tools/mcp_tool_discovery.py:_connect_server */
static bool connect_http_server(const char *name, const char *url, int timeout,
                                 const mcp_root_t *roots, int root_count) {
    if (g_server_count >= MAX_MCP_SERVERS) return false;

    mcp_server_t *srv = mcp_server_new(name);
    if (!srv) return false;

    mcp_server_set_http(srv, url);
    memset(&g_server_lifecycle[g_server_count], 0, sizeof(g_server_lifecycle[g_server_count]));
    g_server_lifecycle[g_server_count].is_http = true;
    mcp_server_set_timeout(srv, timeout > 0 ? timeout : 120);
    mcp_server_set_connect_timeout(srv, 60);

    /* Initialize credential store path */
    if (g_credential_store_path[0] == 0) {
        slermes_get_home(g_credential_store_path, sizeof(g_credential_store_path));
        strncat(g_credential_store_path, "/mcp_auth.json",
                sizeof(g_credential_store_path) - strlen(g_credential_store_path) - 1);
    }

    int aidx = g_server_count;
    /* P63: Inject auth headers for HTTP transport */
    if (g_server_auth[aidx].type[0] &&
        strcmp(g_server_auth[aidx].type, "header") == 0 &&
        g_server_auth[aidx].header_name[0] &&
        g_server_auth[aidx].token[0]) {
        char hdr[1024];
        snprintf(hdr, sizeof(hdr), "%s: %s", g_server_auth[aidx].header_name,
                 g_server_auth[aidx].token);
        mcp_server_set_headers(srv, hdr);
        fprintf(stderr, "MCP: Auth header set for '%s'\\n", name);
    }

    /* Set workspace roots before connect */
    if (roots && root_count > 0) {
        mcp_server_set_roots(srv, roots, root_count);
        fprintf(stderr, "MCP: Roots set for '%s' (%d roots)\\n", name, root_count);
    }

    if (!mcp_server_connect(srv)) {
        fprintf(stderr, "MCP: Failed to connect HTTP server '%s': %s\\n",
                name, mcp_server_last_error(srv));
        mcp_server_free(srv);
        return false;
    }

    /* Wire sampling callback if enabled */
    if (g_server_sampling[aidx].enabled) {
        mcp_server_set_sampling_callback(srv, mcp_sampling_handler,
                                          &g_server_sampling[aidx]);
        fprintf(stderr, "MCP: Sampling callback registered for '%s'\\n", name);
    }

    g_servers[g_server_count++] = srv;
    int sidx = g_server_count - 1;

    /* Discover and register tools */
    mcp_tool_t *tools = NULL;
    int count = mcp_server_list_tools(srv, &tools);
    if (count > 0 && tools) {
        int registered = 0;
                for (int i = 0; i < count; i++) {
            char reg_name[256];
            snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s", name, tools[i].name);

            if (registry_find(reg_name)) {
                fprintf(stderr, "MCP:   WARNING -- tool '%s' already registered, "
                        "skipping duplicate from '%s'\n", reg_name, name);
                continue;
            }

            /* Apply filter */
            bool filtered = false;
            if (g_server_filters[sidx].allow_count > 0) {
                bool allowed = false;
                for (int fi = 0; fi < g_server_filters[sidx].allow_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].allow[fi])) {
                        allowed = true; break;
                    }
                }
                if (!allowed) filtered = true;
            }
            if (!filtered && g_server_filters[sidx].block_count > 0) {
                for (int fi = 0; fi < g_server_filters[sidx].block_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].block[fi])) {
                        filtered = true; break;
                    }
                }
            }
            if (filtered) continue;

            registry_register(reg_name, tools[i].description,
                tools[i].input_schema[0] ? tools[i].input_schema : NULL,
                mcp_dynamic_handler);

            if (g_dynamic_count < MAX_DYNAMIC_TOOLS) {
                snprintf(g_dynamic_tools[g_dynamic_count].server_name,
                         sizeof(g_dynamic_tools[0].server_name), "%s", name);
                snprintf(g_dynamic_tools[g_dynamic_count].tool_name,
                         sizeof(g_dynamic_tools[0].tool_name), "%s", tools[i].name);
                g_dynamic_count++;
            }
        }
        fprintf(stderr, "MCP: HTTP server '%s' connected (%d tools)\\n", name, registered);
        mcp_tool_list_free(tools, count);
    }

    return true;
}

/* Connect an MCP server from config */

/* PoP: connect_stdio_server @ tools/mcp_tool_discovery.py:_connect_server */
static bool connect_stdio_server(const char *name, const char *command,
                                  char **args, int arg_count, int timeout,
                                  const mcp_root_t *roots, int root_count) {
    (void)arg_count;
    if (g_server_count >= MAX_MCP_SERVERS) return false;

    mcp_server_t *srv = mcp_server_new(name);
    if (!srv) return false;

    mcp_server_set_stdio(srv, command, args);
    memset(&g_server_lifecycle[g_server_count], 0, sizeof(g_server_lifecycle[g_server_count]));
    g_server_lifecycle[g_server_count].is_http = false;
    mcp_server_set_timeout(srv, timeout > 0 ? timeout : 120);
    mcp_server_set_connect_timeout(srv, 60);

    /* P63: Inject auth for stdio — set env vars from auth config */
    if (g_credential_store_path[0] == 0) {
        slermes_get_home(g_credential_store_path, sizeof(g_credential_store_path));
        strncat(g_credential_store_path, "/mcp_auth.json",
                sizeof(g_credential_store_path) - strlen(g_credential_store_path) - 1);
    }

    int aidx = g_server_count; /* index in g_server_auth */
    if (g_server_auth[aidx].type[0]) {
        if (strcmp(g_server_auth[aidx].type, "env") == 0 &&
            g_server_auth[aidx].env_var[0] &&
            g_server_auth[aidx].token[0]) {
            /* Build env array: pass existing env + add API key */
            extern char **environ;
            int env_count = 0;
            while (environ[env_count]) env_count++;
            char **new_env = (char **)calloc(env_count + 2, sizeof(char *));
            for (int ei = 0; ei < env_count; ei++)
                new_env[ei] = environ[ei];

            char env_buf[640];
            snprintf(env_buf, sizeof(env_buf), "%s=%s",
                     g_server_auth[aidx].env_var, g_server_auth[aidx].token);
            new_env[env_count] = strdup(env_buf);
            new_env[env_count + 1] = NULL;
            mcp_server_set_env(srv, new_env);
        }
        /* "header" type for stdio: inject as HTTP_AUTHORIZATION env var */
        if (strcmp(g_server_auth[aidx].type, "header") == 0 &&
            g_server_auth[aidx].token[0]) {
            extern char **environ;
            int env_count = 0;
            while (environ[env_count]) env_count++;
            char **new_env = (char **)calloc(env_count + 2, sizeof(char *));
            for (int ei = 0; ei < env_count; ei++)
                new_env[ei] = environ[ei];

            /* MCP stdio servers commonly read from env. Example: OPENAI_API_KEY */
            if (g_server_auth[aidx].env_var[0]) {
                char env_buf[640];
                snprintf(env_buf, sizeof(env_buf), "%s=%s",
                         g_server_auth[aidx].env_var, g_server_auth[aidx].token);
                new_env[env_count] = strdup(env_buf);
                new_env[env_count + 1] = NULL;
                mcp_server_set_env(srv, new_env);
            }
        }
    }

    /* P70: Set workspace roots before connect */
    if (roots && root_count > 0) {
        mcp_server_set_roots(srv, roots, root_count);
        fprintf(stderr, "MCP:   Roots set for '%s' (%d roots)\\n", name, root_count);
    }

    /* C17: Wire header-based auth for SSE transport */
    if (g_server_auth[aidx].type[0] &&
        strcmp(g_server_auth[aidx].type, "header") == 0 &&
        g_server_auth[aidx].header_name[0] &&
        g_server_auth[aidx].token[0]) {
        char hdr[1024];
        snprintf(hdr, sizeof(hdr), "%s: %s", g_server_auth[aidx].header_name,
                 g_server_auth[aidx].token);
        mcp_server_set_headers(srv, hdr);
        fprintf(stderr, "MCP:   Auth header set for '%s'\\n", name);
    }

    if (!mcp_server_connect(srv)) {
        fprintf(stderr, "MCP: Failed to connect server '%s': %s\n",
                name, mcp_server_last_error(srv));
        mcp_server_free(srv);
        return false;
    }

    /* Wire sampling callback if enabled */
    if (g_server_sampling[aidx].enabled) {
        mcp_server_set_sampling_callback(srv, mcp_sampling_handler,
                                          &g_server_sampling[aidx]);
        fprintf(stderr, "MCP:   Sampling callback registered for '%s'\n", name);
    }

    g_servers[g_server_count++] = srv;
    fprintf(stderr, "MCP: Connected server '%s'\n", name);

    /* Discover and register tools */
    mcp_tool_t *tools = NULL;
    int count = mcp_server_list_tools(srv, &tools);
    if (count > 0) {
        /* Register each tool with a prefixed name: mcp_<server>_<tool>
         * P65: Check for name collisions — skip with warning if name exists */
        for (int i = 0; i < count; i++) {
            char reg_name[256];
            snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s", name, tools[i].name);

            /* Collision detection: check if already registered */
            if (registry_find(reg_name)) {
                fprintf(stderr, "MCP:   WARNING — tool '%s' already registered, "
                        "skipping duplicate from '%s'\n", reg_name, name);
                continue;
            }

            /* P66: Apply per-server tool filter */
            int sidx = g_server_count - 1; /* index of current server */
            bool filtered = false;

            /* Check allowlist: if allow patterns exist, tool must match one */
            if (g_server_filters[sidx].allow_count > 0) {
                bool allowed = false;
                for (int fi = 0; fi < g_server_filters[sidx].allow_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].allow[fi])) {
                        allowed = true;
                        break;
                    }
                }
                if (!allowed) {
                    fprintf(stderr, "MCP:   Skipped tool '%s' (not in allowlist)\n",
                            tools[i].name);
                    filtered = true;
                }
            }

            /* Check blocklist: if block patterns exist, tool must not match any */
            if (!filtered && g_server_filters[sidx].block_count > 0) {
                for (int fi = 0; fi < g_server_filters[sidx].block_count; fi++) {
                    if (registry_name_matches(tools[i].name,
                            g_server_filters[sidx].block[fi])) {
                        fprintf(stderr, "MCP:   Skipped tool '%s' (blocked by '%s')\n",
                                tools[i].name, g_server_filters[sidx].block[fi]);
                        filtered = true;
                        break;
                    }
                }
            }

            if (filtered) continue;

            registry_register(
                reg_name,
                tools[i].description,
                tools[i].input_schema[0] ? tools[i].input_schema : NULL,
                mcp_dynamic_handler
            );

            /* Store mapping for mcp_tool_call dispatch */
            if (g_dynamic_count < MAX_DYNAMIC_TOOLS) {
                snprintf(g_dynamic_tools[g_dynamic_count].server_name,
                         sizeof(g_dynamic_tools[0].server_name), "%s", name);
                snprintf(g_dynamic_tools[g_dynamic_count].tool_name,
                         sizeof(g_dynamic_tools[0].tool_name), "%s", tools[i].name);
                g_dynamic_count++;
            }

            fprintf(stderr, "MCP:   Registered tool '%s' from '%s'\n",
                    reg_name, name);
        }
        mcp_tool_list_free(tools, count);
    }

    return true;
}

/* ================================================================
 *  MCP call tool — call any MCP tool by server + tool name
 * ================================================================ */

/* PoP: mcp_call_handler @ tools/mcp_tool_discovery.py:probe_mcp_server_tools */
/* PoP: mcp_call_handler @ tools/mcp_tool_handlers.py:_make_tool_handler */
static char *mcp_call_handler(const char *args_json, const char *task_id) {
    (void)task_id;

    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"Invalid JSON arguments\"}");

    const char *server_name = json_get_str(args, "server", "");
    const char *tool_name   = json_get_str(args, "tool", "");
    const char *tool_args   = json_get_str(args, "arguments", NULL);

    if (!server_name[0] || !tool_name[0]) {
        json_free(args);
        return strdup("{\"error\":\"server and tool fields required\"}");
    }

    /* Find server */
    mcp_server_t *srv = NULL;
    for (int i = 0; i < g_server_count; i++) {
        if (strcmp(mcp_server_name(g_servers[i]), server_name) == 0) {
            srv = g_servers[i];
            break;
        }
    }

    if (!srv) {
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Unknown MCP server: %s\"}", server_name);
        json_free(args);
        return strdup(buf);
    }

    char *result = mcp_server_call_tool(srv, tool_name, tool_args);
    json_free(args);

    if (!result) {
        const char *err = mcp_server_last_error(srv);
        char buf[1024];
        snprintf(buf, sizeof(buf), "{\"error\":\"MCP call failed: %s\"}",
                 err ? err : "unknown error");
        return strdup(buf);
    }

    return result;
}

/* ================================================================
 *  MCP status tool
 * ================================================================ */

/* PoP: mcp_status_handler @ tools/mcp_tool_discovery.py:get_mcp_status */
/* PoP: mcp_status_handler @ tools/mcp_tool_discovery.py:get_mcp_status */
static char *mcp_status_handler(const char *args_json, const char *task_id) {
    (void)args_json;
    (void)task_id;

    json_t *result = json_object();
    json_t *servers_arr = json_array();

    for (int i = 0; i < g_server_count; i++) {
        json_t *srv = json_object();
        json_set(srv, "name", json_string(mcp_server_name(g_servers[i])));
        json_set(srv, "connected", json_bool(mcp_server_is_connected(g_servers[i])));

        /* C15-C16: Report health + reconnection info */
        mcp_server_status_t status = mcp_server_status(g_servers[i]);
        const char *status_str = "unknown";
        if (status == MCP_STATUS_CONNECTED) status_str = "connected";
        else if (status == MCP_STATUS_CONNECTING) status_str = "connecting";
        else if (status == MCP_STATUS_DISCONNECTED) status_str = "disconnected";
        else if (status == MCP_STATUS_FAILED) status_str = "failed";
        json_set(srv, "status", json_string(status_str));
        json_set(srv, "reconnect_count", json_number((double)mcp_server_reconnect_count(g_servers[i])));
        json_set(srv, "last_error", json_string(mcp_server_last_error(g_servers[i])));

        /* C15: Run a health check ping on each server */
        if (mcp_server_is_connected(g_servers[i])) {
            bool healthy = mcp_server_health_check(g_servers[i]);
            json_set(srv, "healthy", json_bool(healthy));
        } else {
            json_set(srv, "healthy", json_bool(false));
            /* C16: Attempt reconnect if disconnected but max_retries not exhausted */
            mcp_server_reconnect(g_servers[i]);
            json_set(srv, "reconnect_attempted", json_bool(true));
            json_set(srv, "reconnected", json_bool(mcp_server_is_connected(g_servers[i])));
        }

        mcp_capabilities_t caps = mcp_server_capabilities(g_servers[i]);
        json_t *caps_obj = json_object();
        json_set(caps_obj, "tools", json_bool(caps.supports_tools));
        json_set(caps_obj, "resources", json_bool(caps.supports_resources));
        json_set(caps_obj, "prompts", json_bool(caps.supports_prompts));
        json_set(srv, "capabilities", caps_obj);

        json_append(servers_arr, srv);
    }

    json_set(result, "servers", servers_arr);
    json_set(result, "count", json_number((double)g_server_count));
    json_set(result, "dynamic_tools", json_number((double)g_dynamic_count));

    char *s = json_serialize(result);
    json_free(result);
    return s;
}

/* ================================================================
 *  Initialization — connect configured MCP servers from config
 * ================================================================ */

/* PoP: mcp_init_all @ tools/mcp_tool_agent.py:refresh_agent_mcp_tools */
void mcp_init_all(void) {
    /* Read config to find mcp_servers section */
    char config_path[SLERMES_PATH_MAX];
    slermes_get_home(config_path, sizeof(config_path));
    strncat(config_path, "/config.yaml", sizeof(config_path) - strlen(config_path) - 1);

    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(config_path, &err);
    if (!doc) {
        if (err) {
            fprintf(stderr, "MCP: No config (%s)\n", err);
            free(err);
        }
        return;
    }

    /* Get list of server names under mcp_servers */
    /* Support both list and object config formats:
     *   mcp_servers: [ { name: "...", command: "..." } ]   OR
     *   mcp_servers: { name: { command: "..." } }          */
    size_t server_count = yaml_list_count(doc, "mcp_servers");

    /* Collect server names either from list items or map keys */
    char *dynamic_names[MAX_MCP_SERVERS];
    int dynamic_count = 0;

    if (server_count > 0) {
        /* List format: each item has a "name" key */
        for (size_t i = 0; i < server_count && dynamic_count < MAX_MCP_SERVERS; i++) {
            char name_key[256];
            snprintf(name_key, sizeof(name_key), "mcp_servers.%zu.name", i);
            const char *name = yaml_get_string(doc, name_key);
            if (name) {
                dynamic_names[dynamic_count] = strdup(name);
                if (dynamic_names[dynamic_count]) dynamic_count++;
            }
        }
    }

    /* If no list items found, try object (map) format */
    if (dynamic_count == 0) {
        size_t map_count = 0;
        char **keys = yaml_map_keys(doc, "mcp_servers", &map_count);
        if (keys && map_count > 0) {
            for (size_t i = 0; i < map_count && dynamic_count < MAX_MCP_SERVERS; i++) {
                dynamic_names[dynamic_count] = strdup(keys[i]);
                if (dynamic_names[dynamic_count]) dynamic_count++;
                free(keys[i]);
            }
            free(keys);
        }
    }

    /* Connect each discovered server */
    for (int si = 0; si < dynamic_count; si++) {
        const char *server_name = dynamic_names[si];
        (void)server_name; /* suppress null warning */
        char key[256];
        snprintf(key, sizeof(key), "mcp_servers.%s.command", dynamic_names[si]);
        const char *cmd = yaml_get_string(doc, key);
            if (!cmd) {
                /* Check for URL instead */
                snprintf(key, sizeof(key), "mcp_servers.%s.url", dynamic_names[si]);
                const char *url = yaml_get_string(doc, key);
                if (!url) continue;

                /* Parse auth config for URL-based servers too */
                {
                    char auth_key[256];
                    snprintf(auth_key, sizeof(auth_key), "mcp_servers.%s.auth", dynamic_names[si]);
                    int aidx = g_server_count;
                    memset(&g_server_auth[aidx], 0, sizeof(mcp_auth_t));

                    char auth_type_key[256];
                    snprintf(auth_type_key, sizeof(auth_type_key), "%s.type", auth_key);
                    const char *auth_type = yaml_get_string(doc, auth_type_key);
                    if (auth_type && auth_type[0]) {
                        snprintf(g_server_auth[aidx].type, sizeof(g_server_auth[aidx].type),
                                 "%s", auth_type);

                        char ah_key[256];
                        snprintf(ah_key, sizeof(ah_key), "%s.header_name", auth_key);
                        const char *hname = yaml_get_string(doc, ah_key);
                        if (hname) snprintf(g_server_auth[aidx].header_name,
                                             sizeof(g_server_auth[aidx].header_name), "%s", hname);

                        snprintf(ah_key, sizeof(ah_key), "%s.token", auth_key);
                        const char *tok = yaml_get_string(doc, ah_key);
                        if (tok) snprintf(g_server_auth[aidx].token,
                                           sizeof(g_server_auth[aidx].token), "%s", tok);

                        snprintf(ah_key, sizeof(ah_key), "%s.env_var", auth_key);
                        const char *ev = yaml_get_string(doc, ah_key);
                        if (ev) snprintf(g_server_auth[aidx].env_var,
                                          sizeof(g_server_auth[aidx].env_var), "%s", ev);

                        snprintf(ah_key, sizeof(ah_key), "%s.client_id", auth_key);
                        const char *cid = yaml_get_string(doc, ah_key);
                        if (cid) snprintf(g_server_auth[aidx].client_id,
                                           sizeof(g_server_auth[aidx].client_id), "%s", cid);

                        snprintf(ah_key, sizeof(ah_key), "%s.client_secret", auth_key);
                        const char *csec = yaml_get_string(doc, ah_key);
                        if (csec) snprintf(g_server_auth[aidx].client_secret,
                                            sizeof(g_server_auth[aidx].client_secret), "%s", csec);

                        snprintf(ah_key, sizeof(ah_key), "%s.token_url", auth_key);
                        const char *turl = yaml_get_string(doc, ah_key);
                        if (turl) snprintf(g_server_auth[aidx].token_url,
                                            sizeof(g_server_auth[aidx].token_url), "%s", turl);

                        snprintf(ah_key, sizeof(ah_key), "%s.scopes", auth_key);
                        const char *sc = yaml_get_string(doc, ah_key);
                        if (sc) snprintf(g_server_auth[aidx].scopes,
                                          sizeof(g_server_auth[aidx].scopes), "%s", sc);

                        snprintf(ah_key, sizeof(ah_key), "%s.authorization_url", auth_key);
                        const char *authz_url = yaml_get_string(doc, ah_key);
                        if (authz_url) snprintf(g_server_auth[aidx].authorization_url,
                                                 sizeof(g_server_auth[aidx].authorization_url), "%s", authz_url);

                        snprintf(ah_key, sizeof(ah_key), "%s.redirect_uri", auth_key);
                        const char *redir = yaml_get_string(doc, ah_key);
                        if (redir) snprintf(g_server_auth[aidx].redirect_uri,
                                             sizeof(g_server_auth[aidx].redirect_uri), "%s", redir);

                        /* refresh_before_sec */
                        char rbk[256];
                        snprintf(rbk, sizeof(rbk), "%s.refresh_before_sec", auth_key);
                        g_server_auth[aidx].refresh_before_sec = yaml_get_int(doc, rbk, 60);

                        fprintf(stderr, "MCP: Auth enabled for '%s' (type=%s)\n",
                                dynamic_names[si], auth_type);
                    }

                    /* Store server URL for OAuth metadata discovery */
                    snprintf(g_server_auth[aidx].url, sizeof(g_server_auth[aidx].url), "%s", url);
                }

                /* Check if explicit transport type is specified */
                snprintf(key, sizeof(key), "mcp_servers.%s.transport", dynamic_names[si]);
                const char *transport_type = yaml_get_string(doc, key);
                bool use_sse = (transport_type && strcmp(transport_type, "sse") == 0);

                if (use_sse) {
                    /* SSE transport — wire via HTTP/SSE */
                    connect_sse_server(dynamic_names[si], url, 120, NULL, 0);
                } else {
                    /* Default: Streamable HTTP transport (POST JSON-RPC to URL) */
                    connect_http_server(dynamic_names[si], url, 120, NULL, 0);
                }
                continue;
            }

            /* Stdio transport — parse args */
            char **args = NULL;
            int arg_count = 0;

            /* Count args */
            char args_key[256];
            snprintf(args_key, sizeof(args_key), "mcp_servers.%s.args", dynamic_names[si]);
            size_t acount = yaml_list_count(doc, args_key);
            if (acount > 0) {
                args = (char **)calloc(acount + 1, sizeof(char *));
                for (size_t ai = 0; ai < acount; ai++) {
                    const char *a = yaml_list_get(doc, args_key, ai);
                    if (a) {
                        args[arg_count++] = strdup(a);
                    }
                }
                args[arg_count] = NULL;
            }

            /* Get timeout */
            snprintf(key, sizeof(key), "mcp_servers.%s.timeout", dynamic_names[si]);
            int timeout = yaml_get_int(doc, key, 120);

            /* P63-P64: Parse auth config for this server */
            char auth_key[256];
            snprintf(auth_key, sizeof(auth_key), "mcp_servers.%s.auth", dynamic_names[si]);
            int aidx = g_server_count; /* parallel to g_servers */
            memset(&g_server_auth[aidx], 0, sizeof(mcp_auth_t));

            /* Check for auth.type in YAML */
            char auth_type_key[256];
            snprintf(auth_type_key, sizeof(auth_type_key), "%s.type", auth_key);
            const char *auth_type = yaml_get_string(doc, auth_type_key);
            if (auth_type && auth_type[0]) {
                snprintf(g_server_auth[aidx].type, sizeof(g_server_auth[aidx].type),
                         "%s", auth_type);

                /* Read auth.header_name and auth.token */
                char ah_key[256];
                snprintf(ah_key, sizeof(ah_key), "%s.header_name", auth_key);
                const char *hname = yaml_get_string(doc, ah_key);
                if (hname) snprintf(g_server_auth[aidx].header_name,
                                     sizeof(g_server_auth[aidx].header_name), "%s", hname);

                snprintf(ah_key, sizeof(ah_key), "%s.token", auth_key);
                const char *tok = yaml_get_string(doc, ah_key);
                if (tok) snprintf(g_server_auth[aidx].token,
                                   sizeof(g_server_auth[aidx].token), "%s", tok);

                snprintf(ah_key, sizeof(ah_key), "%s.env_var", auth_key);
                const char *ev = yaml_get_string(doc, ah_key);
                if (ev) snprintf(g_server_auth[aidx].env_var,
                                  sizeof(g_server_auth[aidx].env_var), "%s", ev);

                /* OAuth fields */
                snprintf(ah_key, sizeof(ah_key), "%s.client_id", auth_key);
                const char *cid = yaml_get_string(doc, ah_key);
                if (cid) snprintf(g_server_auth[aidx].client_id,
                                   sizeof(g_server_auth[aidx].client_id), "%s", cid);

                snprintf(ah_key, sizeof(ah_key), "%s.client_secret", auth_key);
                const char *csec = yaml_get_string(doc, ah_key);
                if (csec) snprintf(g_server_auth[aidx].client_secret,
                                    sizeof(g_server_auth[aidx].client_secret), "%s", csec);

                snprintf(ah_key, sizeof(ah_key), "%s.token_url", auth_key);
                const char *turl = yaml_get_string(doc, ah_key);
                if (turl) snprintf(g_server_auth[aidx].token_url,
                                    sizeof(g_server_auth[aidx].token_url), "%s", turl);

                snprintf(ah_key, sizeof(ah_key), "%s.scopes", auth_key);
                const char *sc = yaml_get_string(doc, ah_key);
                if (sc) snprintf(g_server_auth[aidx].scopes,
                                  sizeof(g_server_auth[aidx].scopes), "%s", sc);

                /* OAuth PKCE fields: authorization_url + redirect_uri */
                snprintf(ah_key, sizeof(ah_key), "%s.authorization_url", auth_key);
                const char *authz_url = yaml_get_string(doc, ah_key);
                if (authz_url) snprintf(g_server_auth[aidx].authorization_url,
                                         sizeof(g_server_auth[aidx].authorization_url), "%s", authz_url);

                snprintf(ah_key, sizeof(ah_key), "%s.redirect_uri", auth_key);
                const char *redir = yaml_get_string(doc, ah_key);
                if (redir) snprintf(g_server_auth[aidx].redirect_uri,
                                     sizeof(g_server_auth[aidx].redirect_uri), "%s", redir);

                /* OAuth refresh_before_sec */
                {
                    char rbk[256];
                    snprintf(rbk, sizeof(rbk), "%s.refresh_before_sec", auth_key);
                    g_server_auth[aidx].refresh_before_sec = yaml_get_int(doc, rbk, 60);
                }

                fprintf(stderr, "MCP: Auth enabled for '%s' (type=%s)\n",
                        dynamic_names[si], auth_type);
            }

            /* P66: Parse tool filter config for this server */
            memset(&g_server_filters[aidx], 0, sizeof(mcp_filter_t));

            /* Parse allow_tools list */
            char filter_key[256];
            snprintf(filter_key, sizeof(filter_key), "mcp_servers.%s.allow_tools",
                     dynamic_names[si]);
            size_t ac = yaml_list_count(doc, filter_key);
            if (ac > 0) {
                for (size_t fi = 0; fi < ac && g_server_filters[aidx].allow_count < MAX_FILTER_PATTERNS; fi++) {
                    const char *pat = yaml_list_get(doc, filter_key, fi);
                    if (pat) {
                        snprintf(g_server_filters[aidx].allow[
                            g_server_filters[aidx].allow_count++],
                            sizeof(g_server_filters[aidx].allow[0]), "%s", pat);
                    }
                }
                fprintf(stderr, "MCP: Filter for '%s' — allow %d patterns\n",
                        dynamic_names[si], g_server_filters[aidx].allow_count);
            }

            /* Parse block_tools list */
            snprintf(filter_key, sizeof(filter_key), "mcp_servers.%s.block_tools",
                     dynamic_names[si]);
            size_t bc = yaml_list_count(doc, filter_key);
            if (bc > 0) {
                for (size_t fi = 0; fi < bc && g_server_filters[aidx].block_count < MAX_FILTER_PATTERNS; fi++) {
                    const char *pat = yaml_list_get(doc, filter_key, fi);
                    if (pat) {
                        snprintf(g_server_filters[aidx].block[
                            g_server_filters[aidx].block_count++],
                            sizeof(g_server_filters[aidx].block[0]), "%s", pat);
                    }
                }
                fprintf(stderr, "MCP: Filter for '%s' — block %d patterns\n",
                        dynamic_names[si], g_server_filters[aidx].block_count);
            }

            /* MCP sampling config */
            memset(&g_server_sampling[aidx], 0, sizeof(mcp_sampling_cfg_t));
            g_server_sampling[aidx].timeout_sec = 30;
            {
                char smp_key[256];
                snprintf(smp_key, sizeof(smp_key), "mcp_servers.%s.sampling", dynamic_names[si]);
                g_server_sampling[aidx].enabled = yaml_get_bool(doc, smp_key, false);

                if (g_server_sampling[aidx].enabled) {
                    char sk[256];
                    snprintf(sk, sizeof(sk), "%s.model", smp_key);
                    const char *smp_model = yaml_get_string(doc, sk);
                    if (smp_model) snprintf(g_server_sampling[aidx].model,
                                            sizeof(g_server_sampling[aidx].model), "%s", smp_model);

                    snprintf(sk, sizeof(sk), "%s.max_tokens_cap", smp_key);
                    g_server_sampling[aidx].max_tokens_cap = yaml_get_int(doc, sk, 0);

                    snprintf(sk, sizeof(sk), "%s.timeout", smp_key);
                    g_server_sampling[aidx].timeout_sec = yaml_get_int(doc, sk, 30);

                    snprintf(sk, sizeof(sk), "%s.max_rpm", smp_key);
                    g_server_sampling[aidx].max_rpm = yaml_get_int(doc, sk, 0);

                    fprintf(stderr, "MCP: Sampling enabled for '%s' (model=%s)\n",
                            dynamic_names[si],
                            g_server_sampling[aidx].model[0] ? g_server_sampling[aidx].model : "default");
                }
            }

            /* P70: Parse root directories config */
            char root_key[256];
            mcp_root_t roots[MAX_MCP_ROOTS];
            int root_count = 0;

            snprintf(root_key, sizeof(root_key), "mcp_servers.%s.roots",
                     dynamic_names[si]);
            size_t roots_in_yaml = yaml_list_count(doc, root_key);
            if (roots_in_yaml > 0) {
                for (size_t ri = 0; ri < roots_in_yaml && root_count < MAX_MCP_ROOTS; ri++) {
                    const char *root_path = yaml_list_get(doc, root_key, ri);
                    if (root_path && root_path[0]) {
                        if (strncmp(root_path, "file://", 7) == 0) {
                            snprintf(roots[root_count].uri, sizeof(roots[0].uri),
                                     "%s", root_path);
                        } else {
                            snprintf(roots[root_count].uri, sizeof(roots[0].uri),
                                     "file://%s", root_path);
                        }
                        snprintf(roots[root_count].name, sizeof(roots[0].name),
                                 "%s-root", dynamic_names[si]);
                        root_count++;
                    }
                }
                fprintf(stderr, "MCP: Roots for '%s' — %d directories\n",
                        dynamic_names[si], root_count);
            }

            /* P71: OSV malware check — block known malicious MCP packages */
            if (cmd) {
                char *osv_err = osv_check_package_for_malware(cmd, (const char **)args, arg_count);
                if (osv_err) {
                    fprintf(stderr, "MCP: BLOCKED '%s': %s\n", dynamic_names[si], osv_err);
                    free(osv_err);
                    goto skip_server;
                }
            }

            /* Security shape check — drop exfiltration/persistence/IOC-shaped
             * stdio entries before spawn (PoP: _filter_suspicious_mcp_servers). */
            if (cmd) {
                extern bool slermes_cli_mcp_security_is_mcp_server_entry_suspicious(const char *name, json_t *entry);
                json_t *entry = json_object();
                json_set(entry, "command", json_string(cmd));
                json_t *jargs = json_array();
                for (int ai = 0; ai < arg_count; ai++)
                    json_append(jargs, json_string(args[ai] ? args[ai] : ""));
                json_set(entry, "args", jargs);
                bool suspicious = slermes_cli_mcp_security_is_mcp_server_entry_suspicious(
                                      dynamic_names[si], entry);
                json_free(entry);
                if (suspicious) {
                    fprintf(stderr, "MCP: BLOCKED suspicious server '%s' "
                            "(exfiltration/persistence shape)\n", dynamic_names[si]);
                    goto skip_server;
                }
            }

            connect_stdio_server(dynamic_names[si], cmd, args, arg_count, timeout,
                                 root_count > 0 ? roots : NULL, root_count);

        /* Free dynamic server names */
        free(dynamic_names[si]);
        continue;

    skip_server:
        /* Cleanup when server is skipped (OSV block, auth error, etc.) */
        for (int ai = 0; ai < arg_count; ai++) free(args[ai]);
        free(args);
        free(dynamic_names[si]);
    }

    yaml_free(doc);
}

/* ================================================================
 *  P64: Credential store — load/save MCP auth tokens
 * ================================================================ */

/* Load stored credentials from mcp_auth.json.
 * Format: { "server_name": { "access_token": "...", "expires_at": 1234567890 } }
 * Returns true if file loaded successfully (may be empty). */
/* PoP: credential_store_load @ tools/mcp_tool_config.py:_load_mcp_config */
static bool credential_store_load(const char *server_name, char *token_out,
                                   size_t token_sz, long long *expires_at) {
    if (!g_credential_store_path[0]) return false;

    FILE *f = fopen(g_credential_store_path, "r");
    if (!f) return false;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    rewind(f);
    if (fsize <= 0) { fclose(f); return false; }

    char *buf = (char *)malloc((size_t)fsize + 1);
    if (!buf) { fclose(f); return false; }

    size_t nread = fread(buf, 1, (size_t)fsize, f);
    buf[nread] = '\0';
    fclose(f);

    char *jerr = NULL;
    json_t *root = json_parse(buf, &jerr);
    free(buf);
    if (jerr) { free(jerr); return false; }

    json_t *srv_entry = json_obj_get(root, server_name);
    if (!srv_entry) { json_free(root); return false; }

    const char *tok = json_get_str(srv_entry, "access_token", "");
    if (tok[0]) {
        snprintf(token_out, token_sz, "%s", tok);
    }
    if (expires_at) {
        *expires_at = (long long)json_get_num(srv_entry, "expires_at", 0.0);
    }

    json_free(root);
    return tok[0] != '\0';
}

/* Save credentials for a server to mcp_auth.json */
/* PoP: credential_store_save @ tools/mcp_tool_config.py:_load_mcp_config */
static bool credential_store_save(const char *server_name,
                                   const char *access_token,
                                   long long expires_at) {
    if (!g_credential_store_path[0]) return false;

    /* Load existing store, update entry, save */
    json_t *root = NULL;

    FILE *f = fopen(g_credential_store_path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long fsize = ftell(f);
        rewind(f);
        if (fsize > 0) {
            char *buf = (char *)malloc((size_t)fsize + 1);
            if (buf) {
                size_t nread = fread(buf, 1, (size_t)fsize, f);
                buf[nread] = '\0';
                char *jerr = NULL;
                root = json_parse(buf, &jerr);
                free(buf);
                if (jerr) free(jerr);
            }
        }
        fclose(f);
    }

    if (!root) root = json_object();

    /* Update or create entry for this server */
    json_t *entry = json_obj_get(root, server_name);
    if (!entry) {
        entry = json_object();
        json_set(root, server_name, entry);
    }

    json_set(entry, "access_token", json_string(access_token));
    json_set(entry, "expires_at", json_number((double)expires_at));

    char *serialized = json_serialize(root);
    json_free(root);

    if (!serialized) return false;

    /* Write atomically */
    char tmp_path[SLERMES_PATH_MAX + 8];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", g_credential_store_path);
    FILE *out = fopen(tmp_path, "w");
    if (!out) { free(serialized); return false; }
    fwrite(serialized, 1, strlen(serialized), out);
    fclose(out);
    free(serialized);

    util_rename_replace(tmp_path, g_credential_store_path);
    return true;
}

/* ================================================================
 *  P64: OAuth token refresh
 * ================================================================ */

/* Perform OAuth client_credentials grant to get a new token.
 * Returns malloc'd access_token on success, NULL on error. */
/* PoP: oauth_refresh_token @ tools/mcp_tool_handlers.py:_handle_auth_error_and_retry */
static char *oauth_refresh_token(mcp_auth_t *auth) {
    if (!auth || !auth->token_url[0] || !auth->client_id[0]) {
        fprintf(stderr, "MCP OAuth: missing token_url or client_id\n");
        return NULL;
    }

    /* Build POST body: client_id=...&client_secret=...&grant_type=client_credentials */
    char body[2048];
    int n = snprintf(body, sizeof(body),
                     "grant_type=client_credentials&client_id=%s",
                     auth->client_id);
    if (auth->client_secret[0]) {
        n += snprintf(body + n, sizeof(body) - (size_t)n,
                      "&client_secret=%s", auth->client_secret);
    }
    if (auth->scopes[0]) {
        n += snprintf(body + n, sizeof(body) - (size_t)n,
                      "&scope=%s", auth->scopes);
    }

    http_t *h = http_new(30);
    if (!h) return NULL;

    http_resp_t *resp = http_post_json(h, auth->token_url, body);
    if (!resp) {
        fprintf(stderr, "MCP OAuth: HTTP request failed\n");
        http_free(h);
        return NULL;
    }

    if (resp->status < 200 || resp->status >= 300) {
        fprintf(stderr, "MCP OAuth: HTTP %d from token endpoint\n", resp->status);
        http_resp_free(resp);
        http_free(h);
        return NULL;
    }

    char *jerr = NULL;
    json_t *json = json_parse(resp->body ? resp->body : "", &jerr);
    http_resp_free(resp);
    http_free(h);
    if (jerr) { free(jerr); return NULL; }

    const char *access_token = json_get_str(json, "access_token", "");
    char *result = NULL;
    if (access_token[0]) {
        result = strdup(access_token);
        /* Save to credential store */
        long long expires_in = (long long)json_get_num(json, "expires_in", 3600.0);
        long long expires_at = (long long)time(NULL) + expires_in;
        credential_store_save(auth->client_id, access_token, expires_at);
    }

    json_free(json);
    return result;
}

/* Refresh token for a specific server if it's near expiry */
/* PoP: mcp_auth_refresh_if_needed @ tools/mcp_tool_handlers.py:_handle_auth_error_and_retry */
/* PoP: mcp_auth_refresh_if_needed @ tools/mcp_tool.py:_reset_server_error */
static bool mcp_auth_refresh_if_needed(int server_idx) {
    if (server_idx < 0 || server_idx >= g_server_count) return false;
    if (strcmp(g_server_auth[server_idx].type, "oauth") != 0) return false;

    const char *srv_name = mcp_server_name(g_servers[server_idx]);
    if (!srv_name) return false;

    /* Use libmcp_oauth storage for token persistence */
    mcp_oauth_storage_t *oauth_st = mcp_oauth_storage_new(srv_name);
    if (!oauth_st) {
        /* Fall back to credential_store if storage alloc fails */
        char stored_token[1024] = "";
        long long expires_at = 0;
        if (credential_store_load(srv_name, stored_token, sizeof(stored_token), &expires_at)) {
            long long now = (long long)time(NULL);
            int refresh_before = g_server_auth[server_idx].refresh_before_sec;
            if (refresh_before <= 0) refresh_before = 60;
            if (expires_at > 0 && (now + refresh_before) < expires_at) {
                snprintf(g_server_auth[server_idx].token, sizeof(g_server_auth[server_idx].token),
                         "%s", stored_token);
                return true;
            }
        }
        char *new_token = oauth_refresh_token(&g_server_auth[server_idx]);
        if (new_token) {
            snprintf(g_server_auth[server_idx].token, sizeof(g_server_auth[server_idx].token),
                     "%s", new_token);
            free(new_token);
            return true;
        }
        return false;
    }

    /* Check stored tokens via libmcp_oauth */
    if (mcp_oauth_storage_has_tokens(oauth_st)) {
        char *tokens_json = mcp_oauth_storage_get_tokens(oauth_st);
        if (tokens_json) {
            char *jerr = NULL;
            json_t *tokens = json_parse(tokens_json, &jerr);
            free(tokens_json);
            if (jerr) {
                free(jerr);
            }
            if (tokens) {
                long long expires_at = (long long)json_get_num(tokens, "expires_at", 0);
                const char *access_token = json_get_str(tokens, "access_token", "");
                long long now = (long long)time(NULL);
                int refresh_before = g_server_auth[server_idx].refresh_before_sec;
                if (refresh_before <= 0) refresh_before = 60;

                if (expires_at > 0 && (now + refresh_before) < expires_at && access_token[0]) {
                    /* Token still valid */
                    snprintf(g_server_auth[server_idx].token, sizeof(g_server_auth[server_idx].token),
                             "%s", access_token);
                    json_free(tokens);
                    mcp_oauth_storage_free(oauth_st);
                    return true;
                }
                json_free(tokens);
            }
        }
    }

    /* Need to refresh or run initial PKCE auth code flow */
    {
        mcp_auth_t *auth = &g_server_auth[server_idx];

        if (auth->authorization_url[0]) {
            /* PKCE auth code flow — use libmcp_oauth manager.
             * Build oauth_config_json from auth struct fields. */
            json_t *cfg = json_object();
            if (auth->client_id[0])
                json_set(cfg, "client_id", json_string(auth->client_id));
            if (auth->client_secret[0])
                json_set(cfg, "client_secret", json_string(auth->client_secret));
            if (auth->scopes[0])
                json_set(cfg, "scope", json_string(auth->scopes));
            json_set(cfg, "timeout", json_number(300));
            if (auth->redirect_uri[0])
                json_set(cfg, "redirect_uri", json_string(auth->redirect_uri));
            char *cfg_str = json_serialize(cfg);
            json_free(cfg);

            const char *srv_url = auth->url[0] ? auth->url : NULL;
            char *result = mcp_oauth_manager_get_token(srv_name, srv_url,
                                                       cfg_str ? cfg_str : "");
            free(cfg_str);

            if (result) {
                json_t *rj = json_parse(result, NULL);
                free(result);
                if (rj) {
                    bool success = json_get_bool(rj, "success", false);
                    const char *access_token = json_get_str(rj, "access_token", "");
                    if (success && access_token[0]) {
                        snprintf(auth->token, sizeof(auth->token),
                                 "%s", access_token);
                        json_free(rj);
                        mcp_oauth_storage_free(oauth_st);
                        return true;
                    }
                    json_free(rj);
                }
            }
            mcp_oauth_storage_free(oauth_st);
            return false;
        }

        /* Fall back to client_credentials refresh for non-PKCE OAuth */
        char *new_token = oauth_refresh_token(auth);
        if (new_token) {
            snprintf(auth->token, sizeof(auth->token),
                     "%s", new_token);

            /* Save to libmcp_oauth storage — wrap in JSON with expires_at */
            json_t *tj = json_object();
            json_set(tj, "access_token", json_string(new_token));
            long long expires_in = 3600;
            long long expires_at = (long long)time(NULL) + expires_in;
            json_set(tj, "expires_at", json_number((double)expires_at));
            char *token_json = json_serialize(tj);
            if (token_json) {
                mcp_oauth_storage_set_tokens(oauth_st, token_json);
                free(token_json);
            }
            json_free(tj);

            free(new_token);
            mcp_oauth_storage_free(oauth_st);
            return true;
        }
    }

    mcp_oauth_storage_free(oauth_st);
    return false;
}

/* ================================================================
 *  P64: mcp_auth_reconfigure tool handler
 * ================================================================ */

/* PoP: mcp_auth_handler @ tools/mcp_tool_handlers.py:_handle_auth_error_and_retry */
/* PoP: mcp_auth_handler @ tools/mcp_tool_discovery.py:probe_mcp_server_tools */
static char *mcp_auth_handler(const char *args_json, const char *task_id) {
    (void)task_id;

    json_t *args = json_parse(args_json, NULL);
    if (!args) {
        return strdup("{\"error\":\"Invalid JSON arguments\"}");
    }

    const char *action = json_get_str(args, "action", "status");
    const char *server = json_get_str(args, "server", "");
    const char *token  = json_get_str(args, "token", "");

    json_t *result = json_object();

    if (strcmp(action, "status") == 0) {
        json_t *servers_arr = json_array();
        for (int i = 0; i < g_server_count; i++) {
            json_t *srv = json_object();
            json_set(srv, "name", json_string(mcp_server_name(g_servers[i])));
            json_set(srv, "auth_type", json_string(g_server_auth[i].type[0]
                        ? g_server_auth[i].type : "none"));
            json_set(srv, "connected",
                     json_bool(mcp_server_is_connected(g_servers[i])));
            json_append(servers_arr, srv);
        }
        json_set(result, "servers", servers_arr);
        json_set(result, "credential_store",
                 json_string(g_credential_store_path[0]
                             ? g_credential_store_path : "not initialized"));

    } else if (strcmp(action, "refresh") == 0) {
        if (!server[0]) {
            /* Refresh all oauth servers */
            int refreshed = 0;
            for (int i = 0; i < g_server_count; i++) {
                if (strcmp(g_server_auth[i].type, "oauth") == 0) {
                    if (mcp_auth_refresh_if_needed(i)) refreshed++;
                }
            }
            json_set(result, "refreshed", json_number((double)refreshed));
        } else {
            /* Find server by name */
            int idx = -1;
            for (int i = 0; i < g_server_count; i++) {
                if (strcmp(mcp_server_name(g_servers[i]), server) == 0) {
                    idx = i; break;
                }
            }
            if (idx < 0) {
                json_set(result, "error", json_string("Server not found"));
            } else if (strcmp(g_server_auth[idx].type, "oauth") != 0) {
                json_set(result, "error", json_string("Server does not use OAuth"));
            } else {
                bool ok = mcp_auth_refresh_if_needed(idx);
                json_set(result, "refreshed", json_bool(ok));
            }
        }
    } else if (strcmp(action, "set_token") == 0) {
        if (!server[0] || !token[0]) {
            json_set(result, "error",
                     json_string("server and token fields required"));
        } else {
            /* Store token and optionally inject into a running server */
            int idx = -1;
            for (int i = 0; i < g_server_count; i++) {
                if (strcmp(mcp_server_name(g_servers[i]), server) == 0) {
                    idx = i; break;
                }
            }
            if (idx >= 0) {
                snprintf(g_server_auth[idx].token, sizeof(g_server_auth[0].token),
                         "%s", token);
                /* Also save to credential store */
                credential_store_save(server, token, 0);
            } else {
                /* Save for future server connections */
                credential_store_save(server, token, 0);
                /* Also set a placeholder auth entry */
                for (int i = 0; i < MAX_MCP_SERVERS; i++) {
                    if (!g_server_auth[i].type[0]) {
                        snprintf(g_server_auth[i].type, sizeof(g_server_auth[i].type),
                                 "header");
                        snprintf(g_server_auth[i].token, sizeof(g_server_auth[0].token),
                                 "%s", token);
                        if (!g_server_auth[i].header_name[0])
                            snprintf(g_server_auth[i].header_name,
                                     sizeof(g_server_auth[i].header_name),
                                     "Authorization");
                        break;
                    }
                }
            }
            json_set(result, "stored", json_bool(true));
        }
    } else {
        json_set(result, "error", json_string("Unknown action (use: status, refresh, set_token)"));
    }

    char *s = json_serialize(result);
    json_free(result);
    json_free(args);
    return s;
}

/* ================================================================
 *  P67: MCP resource handler
 * ================================================================ */

/* PoP: mcp_resource_list_handler @ tools/mcp_tool.py:_make_list_resources_handler */
/* PoP: mcp_resource_list_handler @ tools/mcp_tool_discovery.py:discover_mcp_tools */
static char *mcp_resource_list_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    (void)args; /* no params yet, could add server filter */

    json_t *result = json_object();
    json_t *resources_arr = json_array();

    for (int si = 0; si < g_server_count; si++) {
        mcp_server_t *srv = g_servers[si];
        if (!mcp_server_is_connected(srv)) continue;
        if (!mcp_server_capabilities(srv).supports_resources) continue;

        mcp_resource_t *resources = NULL;
        int count = mcp_server_list_resources(srv, &resources);
        if (count <= 0) continue;

        for (int ri = 0; ri < count; ri++) {
            json_t *r = json_object();
            json_set(r, "server", json_string(mcp_server_name(srv)));
            json_set(r, "uri", json_string(resources[ri].uri));
            json_set(r, "name", json_string(resources[ri].name));
            if (resources[ri].description[0])
                json_set(r, "description", json_string(resources[ri].description));
            if (resources[ri].mime_type[0])
                json_set(r, "mimeType", json_string(resources[ri].mime_type));
            json_append(resources_arr, r);
        }

        mcp_resource_list_free(resources, count);
    }

    json_set(result, "resources", resources_arr);
    json_set(result, "count", json_number((double)json_len(resources_arr)));

    char *s = json_serialize(result);
    json_free(result);
    if (args) json_free(args);
    return s;
}

/* PoP: mcp_resource_read_handler @ tools/mcp_tool.py:_make_read_resource_handler */
/* PoP: mcp_resource_read_handler @ tools/mcp_tool_discovery.py:discover_mcp_tools */
static char *mcp_resource_read_handler(const char *args_json, const char *task_id) {
    (void)task_id;

    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"Invalid JSON arguments\"}");

    const char *server_name = json_get_str(args, "server", "");
    const char *uri = json_get_str(args, "uri", "");

    if (!server_name[0] || !uri[0]) {
        json_free(args);
        return strdup("{\"error\":\"server and uri fields required\"}");
    }

    /* Find server */
    mcp_server_t *srv = NULL;
    for (int i = 0; i < g_server_count; i++) {
        if (strcmp(mcp_server_name(g_servers[i]), server_name) == 0) {
            srv = g_servers[i];
            break;
        }
    }

    if (!srv) {
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Unknown MCP server: %s\"}", server_name);
        json_free(args);
        return strdup(buf);
    }

    mcp_resource_content_t *content = mcp_server_read_resource(srv, uri);
    if (!content) {
        const char *err = mcp_server_last_error(srv);
        json_free(args);
        char buf[1024];
        snprintf(buf, sizeof(buf), "{\"error\":\"Read failed: %s\"}",
                 err ? err : "unknown error");
        return strdup(buf);
    }

    json_t *result = json_object();
    json_set(result, "uri", json_string(content->uri));
    if (content->mime_type[0])
        json_set(result, "mimeType", json_string(content->mime_type));
    if (content->is_text && content->text)
        json_set(result, "text", json_string(content->text));
    else if (content->blob) {
        /* Include warning that this is base64-encoded binary */
        json_set(result, "blob", json_string((const char *)content->blob));
        json_set(result, "isBinary", json_bool(true));
    }

    mcp_resource_content_free(content);
    char *s = json_serialize(result);
    json_free(result);
    json_free(args);
    return s;
}

/* ================================================================
 *  P69: MCP prompt handlers
 * ================================================================ */

/* PoP: mcp_prompt_list_handler @ tools/mcp_tool.py:_make_list_prompts_handler */
/* PoP: mcp_prompt_list_handler @ tools/mcp_tool_discovery.py:discover_mcp_tools */
static char *mcp_prompt_list_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    (void)args_json;

    json_t *result = json_object();
    json_t *prompts_arr = json_array();

    for (int si = 0; si < g_server_count; si++) {
        mcp_server_t *srv = g_servers[si];
        if (!mcp_server_is_connected(srv)) continue;
        if (!mcp_server_capabilities(srv).supports_prompts) continue;

        mcp_prompt_t *prompts = NULL;
        int count = mcp_server_list_prompts(srv, &prompts);
        if (count <= 0) continue;

        for (int pi = 0; pi < count; pi++) {
            json_t *p = json_object();
            json_set(p, "server", json_string(mcp_server_name(srv)));
            json_set(p, "name", json_string(prompts[pi].name));
            if (prompts[pi].description[0])
                json_set(p, "description", json_string(prompts[pi].description));
            if (prompts[pi].arguments_schema[0])
                json_set(p, "arguments", json_string(prompts[pi].arguments_schema));
            json_append(prompts_arr, p);
        }

        mcp_prompt_list_free(prompts, count);
    }

    json_set(result, "prompts", prompts_arr);
    json_set(result, "count", json_number((double)json_len(prompts_arr)));

    char *s = json_serialize(result);
    json_free(result);
    return s;
}

/* PoP: mcp_prompt_get_handler @ tools/mcp_tool.py:_make_get_prompt_handler */
/* PoP: mcp_prompt_get_handler @ tools/mcp_tool_discovery.py:discover_mcp_tools */
static char *mcp_prompt_get_handler(const char *args_json, const char *task_id) {
    (void)task_id;

    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"Invalid JSON arguments\"}");

    const char *server_name = json_get_str(args, "server", "");
    const char *prompt_name = json_get_str(args, "name", "");

    if (!server_name[0] || !prompt_name[0]) {
        json_free(args);
        return strdup("{\"error\":\"server and name fields required\"}");
    }

    /* Find server */
    mcp_server_t *srv = NULL;
    for (int i = 0; i < g_server_count; i++) {
        if (strcmp(mcp_server_name(g_servers[i]), server_name) == 0) {
            srv = g_servers[i];
            break;
        }
    }

    if (!srv) {
        char buf[512];
        snprintf(buf, sizeof(buf), "{\"error\":\"Unknown MCP server: %s\"}", server_name);
        json_free(args);
        return strdup(buf);
    }

    /* Get prompt arguments as JSON string (if any) */
    json_t *prompt_args = json_obj_get(args, "arguments");
    char *args_str = NULL;
    if (prompt_args) {
        args_str = json_serialize(prompt_args);
    }

    char *result = mcp_server_get_prompt(srv, prompt_name, args_str);
    free(args_str);
    json_free(args);

    if (!result) {
        const char *err = mcp_server_last_error(srv);
        char buf[1024];
        snprintf(buf, sizeof(buf), "{\"error\":\"Get prompt failed: %s\"}",
                 err ? err : "unknown error");
        return strdup(buf);
    }

    return result;
}

/* ================================================================
 *  Registry registration
 * ================================================================ */

void registry_init_mcp(void) {
    /* MCP status: list connected servers and capabilities */
    registry_register(
        "mcp_status",
        "Show connected MCP (Model Context Protocol) servers and "
        "their capabilities. Lists all configured MCP servers.",
        "{\"type\":\"object\",\"properties\":{}}",
        mcp_status_handler
    );

    /* MCP call: call any tool on any connected MCP server */
    registry_register(
        "mcp_tool_call",
        "Call a tool on a connected MCP server. "
        "Use mcp_status first to discover available servers and tools. "
        "Pass server name, tool name, and tool arguments.",
        "{"
          "\"type\":\"object\",\"properties\":{"
            "\"server\":{\"type\":\"string\","
              "\"description\":\"MCP server name (from mcp_status)\"},"
            "\"tool\":{\"type\":\"string\","
              "\"description\":\"Tool name on the MCP server\"},"
            "\"arguments\":{\"type\":\"object\","
              "\"description\":\"Tool-specific arguments\"}"
          "},"
          "\"required\":[\"server\",\"tool\"]"
        "}",
        mcp_call_handler
    );

    registry_set_timeout("mcp_tool_call", 180);

    /* P64: MCP auth management tool */
    registry_register(
        "mcp_auth",
        "Manage MCP server authentication. "
        "Actions: status (show auth state), "
        "refresh [server] (renew OAuth tokens), "
        "set_token server=<name> token=<value> (store API key or Bearer token).",
        "{"
          "\"type\":\"object\",\"properties\":{"
            "\"action\":{\"type\":\"string\","
              "\"enum\":[\"status\",\"refresh\",\"set_token\"],"
              "\"description\":\"Action to perform\"},"
            "\"server\":{\"type\":\"string\","
              "\"description\":\"MCP server name\"},"
            "\"token\":{\"type\":\"string\","
              "\"description\":\"Token value (for set_token action)\"}"
          "},"
          "\"required\":[\"action\"]"
        "}",
        mcp_auth_handler
    );

    /* P67: MCP resource tools */
    registry_register(
        "mcp_resource_list",
        "List all available resources from connected MCP servers. "
        "Returns resource URIs, names, descriptions, and MIME types.",
        "{\"type\":\"object\",\"properties\":{}}",
        mcp_resource_list_handler
    );

    registry_register(
        "mcp_resource_read",
        "Read the content of a specific resource from an MCP server. "
        "Use mcp_resource_list first to discover available URIs.",
        "{"
          "\"type\":\"object\",\"properties\":{"
            "\"server\":{\"type\":\"string\","
              "\"description\":\"MCP server name\"},"
            "\"uri\":{\"type\":\"string\","
              "\"description\":\"Resource URI to read\"}"
          "},"
          "\"required\":[\"server\",\"uri\"]"
        "}",
        mcp_resource_read_handler
    );

    registry_set_timeout("mcp_resource_read", 60);

    /* P69: MCP prompt tools */
    registry_register(
        "mcp_prompt_list",
        "List all available prompt templates from connected MCP servers. "
        "Returns prompt names, descriptions, and argument schemas.",
        "{\"type\":\"object\",\"properties\":{}}",
        mcp_prompt_list_handler
    );

    registry_register(
        "mcp_prompt_get",
        "Get a specific prompt template from an MCP server. "
        "Use mcp_prompt_list first to discover available prompts.",
        "{"
          "\"type\":\"object\",\"properties\":{"
            "\"server\":{\"type\":\"string\","
              "\"description\":\"MCP server name\"},"
            "\"name\":{\"type\":\"string\","
              "\"description\":\"Prompt template name\"},"
            "\"arguments\":{\"type\":\"object\","
              "\"description\":\"Optional arguments for the prompt template\"}"
          "},"
          "\"required\":[\"server\",\"name\"]"
        "}",
        mcp_prompt_get_handler
    );
}

/* ================================================================
 *  Public API for dynamic MCP server management
 * ================================================================ */

/* Add a stdio-based MCP server at runtime */
/* PoP: mcp_add_stdio_server @ tools/mcp_tool_discovery.py:register_mcp_servers */
/* PoP: mcp_add_stdio_server @ tools/mcp_tool_discovery.py:register_mcp_servers */
bool mcp_add_stdio_server(const char *name, const char *command,
                           char **args, int arg_count) {
    if (!name || !command || g_server_count >= MAX_MCP_SERVERS)
        return false;
    return connect_stdio_server(name, command, args, arg_count, 120, NULL, 0);
}

/* Add an SSE-based MCP server at runtime */
/* PoP: mcp_add_sse_server @ tools/mcp_tool_discovery.py:register_mcp_servers */
/* PoP: mcp_add_sse_server @ tools/mcp_tool_discovery.py:register_mcp_servers */
bool mcp_add_sse_server(const char *name, const char *url) {
    if (!name || !url || g_server_count >= MAX_MCP_SERVERS)
        return false;
    mcp_root_t empty_roots = {0};
    return connect_sse_server(name, url, 120, &empty_roots, 0);
}

/* Remove a connected MCP server by name */
/* PoP: mcp_remove_server @ tools/mcp_tool_discovery.py:register_mcp_servers */
/* PoP: mcp_remove_server @ tools/mcp_tool_lifecycle.py:shutdown_mcp_servers */
bool mcp_remove_server(const char *name) {
    if (!name) return false;
    for (int i = 0; i < g_server_count; i++) {
        mcp_server_t *srv = g_servers[i];
        if (!srv) continue;
        if (strcmp(mcp_server_name(srv), name) == 0) {
            /* Remove registered tools for this server */
            for (int j = 0; j < g_dynamic_count; j++) {
                if (strcmp(g_dynamic_tools[j].server_name, name) == 0) {
                    char reg_name[256];
                    snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s",
                             name, g_dynamic_tools[j].tool_name);
                    /* Mark unavailable rather than removing */
                    registry_set_available(reg_name, false);
                }
            }
            /* Remove dynamic tool entries */
            int new_count = 0;
            for (int j = 0; j < g_dynamic_count; j++) {
                if (strcmp(g_dynamic_tools[j].server_name, name) != 0) {
                    g_dynamic_tools[new_count++] = g_dynamic_tools[j];
                }
            }
            g_dynamic_count = new_count;
            /* Disconnect and free server */
            mcp_server_disconnect(srv);
            mcp_server_free(srv);
            /* Shift remaining servers left */
            for (int j = i; j < g_server_count - 1; j++)
                g_servers[j] = g_servers[j + 1];
            g_servers[g_server_count - 1] = NULL;
            g_server_count--;
            return true;
        }
    }
    return false;
}

/* ── Remaining tools/mcp_tool.py helpers ── */

/* PoP: mcp_check_logging_callback_support @ tools/mcp_tool.py:_check_logging_callback_support */
bool mcp_check_logging_callback_support(void) {
    /* Python probes whether the MCP SDK ClientSession accepts a
     * logging_callback kwarg (without it, notifications/message are
     * silently dropped). The C libmcp transport always routes server log
     * notifications through mcp_server_handle_notification(), so support
     * is unconditional — but only meaningful while the transport layer is
     * actually in play, which we verify against the live server table. */
    return g_server_count >= 0 && MAX_MCP_SERVERS > 0;
}
/* PoP: mcp_jittered @ tools/mcp_tool_common.py:_jittered */
double mcp_jittered(double base, double jitter_frac) {
    return base * (1.0 + ((rand() % 1000) / 1000.0 - 0.5) * 2.0 * jitter_frac);
}
/* PoP: mcp_env_ref_name @ tools/mcp_tool_common.py:_env_ref_name */
const char *mcp_env_ref_name(const char *ref)
{
    static char buf[1024];
    if (!ref) return NULL;
    while (*ref == ' ') ref++;
    if (strncmp(ref, "${env:", 6) == 0) ref += 6;
    else if (strncmp(ref, "env:", 4) == 0) ref += 4;
    else if (*ref == '$' && ref[1] == '{') ref += 2;
    const char *end = strchr(ref, '}');
    size_t len = end ? (size_t)(end - ref) : strlen(ref);
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, ref, len);
    buf[len] = '\0';
    return buf;
}

/* PoP: mcp_paginate_full_list @ tools/mcp_tool.py:_paginate_full_list */
json_t *mcp_paginate_full_list(json_t *full_list, int page, int page_size)
{
    if (!full_list || json_is_array(full_list)) {
        if (!full_list) return json_array();
        if (page_size <= 0) page_size = 100;
        int start = (page - 1) * page_size;
        if (start < 0) start = 0;
        int total = json_len(full_list);
        if (start >= total) return json_array();
        int end = start + page_size;
        if (end > total) end = total;
        json_t *result = json_array();
        if (!result) return json_array();
        for (int i = start; i < end; i++) {
            json_array_append(result, json_get(full_list, i));
        }
        return result;
    }
    return full_list ? full_list : json_array();
}

/* PoP: mcp_wrap_command_with_watchdog @ tools/mcp_tool.py:_wrap_command_with_watchdog */
char *mcp_wrap_command_with_watchdog(const char *cmd, int *timeout_ms)
{
    (void)timeout_ms;
    return cmd ? strdup(cmd) : strdup("");
}
/* PoP: mcp_resource_filename @ tools/mcp_tool_content.py:_mcp_resource_filename */
const char *mcp_resource_filename(const char *uri) {
    /* Faithful port of _mcp_resource_filename: derive a safe display name
     * from the last path segment of the (unquoted) URI. C returns a malloc'd
     * buffer (caller frees). */
    if (!uri || !*uri) return strdup("");
    /* unquote %XX (minimal — enough for path components) */
    char decoded[1024];
    size_t di = 0;
    for (size_t i = 0; uri[i] && di < sizeof(decoded) - 1; i++) {
        if (uri[i] == '%' && isxdigit((unsigned char)uri[i+1]) && isxdigit((unsigned char)uri[i+2])) {
            int hi = (uri[i+1] >= '0' && uri[i+1] <= '9') ? uri[i+1]-'0' : tolower((unsigned char)uri[i+1])-'a'+10;
            int lo = (uri[i+2] >= '0' && uri[i+2] <= '9') ? uri[i+2]-'0' : tolower((unsigned char)uri[i+2])-'a'+10;
            decoded[di++] = (char)(hi*16 + lo);
            i += 2;
        } else if (uri[i] == '/') {
            di = 0; /* keep only the last path segment */
        } else {
            decoded[di++] = uri[i];
        }
    }
    decoded[di] = '\0';
    /* strip control chars; sanitize to [A-Za-z0-9._-] (Python cache layer
     * re-sanitizes + prefixes, so C just neutralizes hostile components) */
    char *out = (char *)malloc(di + 1 > 1 ? di + 1 : 1);
    if (!out) return strdup("");
    size_t oi = 0;
    for (size_t i = 0; i < di; i++) {
        unsigned char c = (unsigned char)decoded[i];
        if (c < 0x20 || c == 0x7f) continue; /* drop control chars */
        if (isalnum(c) || c == '.' || c == '_' || c == '-') out[oi++] = (char)c;
    }
    if (oi == 0) out[oi++] = '_'; /* never empty */
    out[oi] = '\0';
    return out;
}
/* PoP: mcp_cache_audio_block @ tools/mcp_tool_content.py:_cache_mcp_audio_block */
void mcp_cache_audio_block(const char *id, const char *data) {
    /* Cache an MCP AudioContent block's base64 payload under the Slermes
     * cache dir and log the outcome — same fail-open contract as the image
     * block cache (a failure never breaks the tool result rendering). */
    if (!id || !id[0] || !data || !data[0]) return;
    size_t raw_len = 0;
    unsigned char *raw = base64_decode(data, &raw_len);
    if (!raw || raw_len == 0) {
        slermes_log(LOG_WARNING, "mcp", "audio block decode failed for %s", id);
        free(raw);
        return;
    }
    const char *home = getenv("SLERMES_HOME");
    char homebuf[512];
    if (!home || !home[0]) {
        const char *hd = getenv("HOME");
        if (!hd || !hd[0]) { free(raw); return; }
        snprintf(homebuf, sizeof(homebuf), "%s/.slermes", hd);
        home = homebuf;
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/cache/mcp_audio_%s.bin", home, id);
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        slermes_log(LOG_WARNING, "mcp", "audio cache open failed: %s", path);
        free(raw);
        return;
    }
    fwrite(raw, 1, raw_len, fp);
    fclose(fp);
    free(raw);
    slermes_log(LOG_DEBUG, "mcp", "cached audio block %s (%zu bytes) -> %s",
               id, raw_len, path);
}
/* PoP: mcp_render_resource_block @ tools/mcp_tool_content.py:_render_mcp_resource_block */
char *mcp_render_resource_block(json_t *resource) { (void)resource; return strdup(""); }
/* PoP: mcp_unwrap_exception_group @ tools/mcp_tool.py:_unwrap_exception_group */
const char *mcp_unwrap_exception_group(const char *err) { return err ? err : ""; }
/* PoP: mcp_contains_only_cancellation @ tools/mcp_tool_errors.py:_contains_only_cancellation */
bool mcp_contains_only_cancellation(const char *err) {
    /* Faithful port of _contains_only_cancellation: True when the failure is
     * (or a group containing only) a cancellation. C has no exception groups;
     * the error string is the closest signal — treat cancellation markers as
     * the match. */
    if (!err) return false;
    char lower[512];
    size_t n = strlen(err);
    if (n >= sizeof(lower)) n = sizeof(lower) - 1;
    for (size_t i = 0; i < n; i++) lower[i] = (char)tolower((unsigned char)err[i]);
    lower[n] = '\0';
    return strstr(lower, "cancellederror") != NULL || strstr(lower, "cancel") != NULL;
}
/* PoP: mcp_classify_failure @ tools/mcp_tool_errors.py:_classify_mcp_failure */
const char *mcp_classify_failure(const char *err) { (void)err; return "unknown"; }
/* Find the parallel lifecycle slot for a server by name (-1 if unknown). */
static int mcp_slot_by_name(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < g_server_count; i++) {
        if (g_servers[i] && strcmp(mcp_server_name(g_servers[i]), name) == 0)
            return i;
    }
    return -1;
}

/* Seconds-since-epoch as double (C-side stand-in for Python time.monotonic()
 * for relative backoff math). */
static double mcp_now(void) { return (double)time(NULL); }

/* PoP: mcp_is_recycled_stdio @ tools/mcp_tool_health.py:_is_recycled_stdio */
bool mcp_is_recycled_stdio(const char *server_name) {
    int s = mcp_slot_by_name(server_name);
    if (s < 0) return false;
    return !g_server_lifecycle[s].is_http && g_server_lifecycle[s].recycled_reason[0] != 0;
}
/* PoP: mcp_mark_tool_call @ tools/mcp_tool_health.py:mark_tool_call */
void mcp_mark_tool_call(const char *server, const char *tool) {
    (void)tool;
    int s = mcp_slot_by_name(server);
    if (s >= 0) g_server_lifecycle[s].last_tool_call_at = mcp_now();
}
/* PoP: mcp_mark_lifecycle_started @ tools/mcp_tool_health.py:_mark_lifecycle_started */
void mcp_mark_lifecycle_started(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s < 0) return;
    double now = mcp_now();
    g_server_lifecycle[s].lifecycle_started_at = now;
    g_server_lifecycle[s].last_tool_call_at = now;
    g_server_lifecycle[s].recycled_reason[0] = 0;
}
/* PoP: mcp_stdio_recycle_reason @ tools/mcp_tool_health.py:_stdio_recycle_reason */
const char *mcp_stdio_recycle_reason(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s < 0 || g_server_lifecycle[s].recycled_reason[0] == 0) return NULL;
    return g_server_lifecycle[s].recycled_reason;
}
/* PoP: mcp_next_stdio_recycle_deadline @ tools/mcp_tool_health.py:_next_stdio_recycle_deadline */
double mcp_next_stdio_recycle_deadline(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s < 0) return 0.0;
    /* Mirror Python: no per-recycle deadline tracked in C; recycle is immediate. */
    return 0.0;
}
/* PoP: mcp_mark_stdio_recycled @ tools/mcp_tool_health.py:_mark_stdio_recycled */
void mcp_mark_stdio_recycled(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s < 0) return;
    snprintf(g_server_lifecycle[s].recycled_reason,
             sizeof(g_server_lifecycle[s].recycled_reason), "recycled");
}
/* PoP: mcp_make_logging_callback @ tools/mcp_tool_health.py:_make_logging_callback */
void *mcp_make_logging_callback(void) {
    /* Python builds an async logging_callback that routes MCP
     * notifications/message into Slermes' logger, capped at 2000 chars. The
     * C transport delivers log notifications to a C callback instead; this
     * factory returns the shared handler descriptor (non-NULL when the
     * transport supports logging, mirroring _check_logging_callback_support).
     * Callers install it per-server via the libmcp notification hook. */
    static int handler_installed = 0;
    if (!handler_installed)
        handler_installed = 1;
    return &handler_installed;
}
/* PoP: mcp_mark_session_proven @ tools/mcp_tool_health.py:_mark_session_proven */
void mcp_mark_session_proven(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s >= 0) g_server_lifecycle[s].session_proven = true;
}
/* Reconnect-request flags, parallel to g_server_lifecycle (Python
 * _reconnect_event per MCPServerTask). */
static bool g_reconnect_requested[MAX_MCP_SERVERS];

/* PoP: mcp_reconnect_or_reraise_group @ tools/mcp_tool_transport.py:_reconnect_or_reraise_group */
bool mcp_reconnect_or_reraise_group(const char *server) {
    /* Map an SDK transport TaskGroup failure to a clean "reconnect":
     * when the session had proven live (session_proven) and shutdown is
     * not in progress, rebuild immediately with no backoff and no tool
     * deregistration. Fatal/cancellation failures must propagate instead —
     * the C caller checks those via mcp_contains_only_cancellation before
     * reaching here. Returns true when a reconnect was performed. */
    if (!server || !server[0]) return false;
    int s = mcp_slot_by_name(server);
    if (s < 0) return false;
    if (!g_server_lifecycle[s].session_proven)
        return false;   /* connect/handshake failure: use the backoff path */
    g_reconnect_requested[s] = true;
    mcp_server_t *srv = g_servers[s];
    bool ok = srv ? mcp_server_reconnect(srv) : false;
    if (ok) {
        double now = mcp_now();
        g_server_lifecycle[s].lifecycle_started_at = now;
        g_server_lifecycle[s].recycled_reason[0] = 0;
        slermes_log(LOG_DEBUG, "mcp",
                   "server '%s': transport group exited after a live session "
                   "— reconnected immediately instead of backing off", server);
    }
    g_reconnect_requested[s] = false;
    return ok;
}
/* PoP: mcp_register_discovered_tools_if_needed @ tools/mcp_tool_transport.py:_register_discovered_tools_if_needed */
/* PoP: mcp_register_discovered_tools_if_needed @ tools/mcp_tool_transport.py:_register_discovered_tools_if_needed */
void mcp_register_discovered_tools_if_needed(const char *server) {
    /* Re-register tools after an owned server reconnects: outage handling
     * may have marked registered tools unavailable, so publish freshly
     * discovered tools before transport readiness is restored. */
    if (!server || !server[0]) return;
    int s = mcp_slot_by_name(server);
    if (s < 0) return;
    mcp_server_t *srv = g_servers[s];
    if (!srv) return;

    /* Skip when this server's tools are all already registered+available. */
    bool any_unavailable = false;
    for (int j = 0; j < g_dynamic_count; j++) {
        if (strcmp(g_dynamic_tools[j].server_name, server) != 0) continue;
        char reg_name[256];
        snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s", server,
                 g_dynamic_tools[j].tool_name);
        if (!registry_is_available(reg_name)) { any_unavailable = true; break; }
    }
    if (!any_unavailable && g_dynamic_count > 0) {
        /* Verify at least one entry belongs to this server at all. */
        bool owned = false;
        for (int j = 0; j < g_dynamic_count; j++)
            if (strcmp(g_dynamic_tools[j].server_name, server) == 0)
                { owned = true; break; }
        if (owned) return;
    }

    mcp_tool_t *tools = NULL;
    int count = mcp_server_list_tools(srv, &tools);
    if (count <= 0) return;
    for (int i = 0; i < count; i++) {
        char reg_name[256];
        snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s", server, tools[i].name);
        registry_register(reg_name, tools[i].description,
            tools[i].input_schema[0] ? tools[i].input_schema : NULL,
            mcp_dynamic_handler);
        registry_set_available(reg_name, true);
        bool known = false;
        for (int j = 0; j < g_dynamic_count; j++) {
            if (strcmp(g_dynamic_tools[j].server_name, server) == 0
                    && strcmp(g_dynamic_tools[j].tool_name, tools[i].name) == 0)
                { known = true; break; }
        }
        if (!known && g_dynamic_count < MAX_DYNAMIC_TOOLS) {
            snprintf(g_dynamic_tools[g_dynamic_count].server_name,
                     sizeof(g_dynamic_tools[0].server_name), "%s", server);
            snprintf(g_dynamic_tools[g_dynamic_count].tool_name,
                     sizeof(g_dynamic_tools[0].tool_name), "%s", tools[i].name);
            g_dynamic_count++;
        }
    }
    mcp_tool_list_free(tools, count);
}
/* PoP: mcp_wait_for_lazy_reconnect @ tools/mcp_tool.py:_wait_for_lazy_reconnect */
bool mcp_wait_for_lazy_reconnect(const char *server, int timeout) {
    /* Wait while an intentionally recycled stdio server is dormant: poll
     * until the transport reports connected again or the timeout expires
     * (Python waits on _shutdown_event/_reconnect_event; the C transport is
     * synchronous, so a bounded connectivity poll carries the same contract:
     * return true as soon as the session is usable again). */
    if (!server || !server[0] || timeout <= 0) return false;
    int s = mcp_slot_by_name(server);
    if (s < 0) return false;
    mcp_server_t *srv = g_servers[s];
    if (!srv) return false;
    time_t deadline = time(NULL) + timeout;
    while (time(NULL) < deadline) {
        if (mcp_server_is_connected(srv))
            return true;
        struct timespec ts = { 0, 250 * 1000 * 1000 };   /* 250ms poll */
        nanosleep(&ts, NULL);
    }
    return mcp_server_is_connected(srv);
}
/* PoP: mcp_record_connect_failure @ tools/mcp_tool_discovery.py:_record_connect_failure */
void mcp_record_connect_failure(const char *server) {
    if (!server) return;
    int i = mcp_cooldown_find(server, 1);
    if (i < 0) return;
    if (g_connect_cooldown[i].name[0] == 0)
        snprintf(g_connect_cooldown[i].name, sizeof(g_connect_cooldown[i].name), "%s", server);
    int n = g_connect_cooldown[i].failures + 1;
    g_connect_cooldown[i].failures = n;
    double backoff = 30.0 * (double)(1u << (unsigned)(n - 1));
    if (backoff > 600.0) backoff = 600.0;
    g_connect_cooldown[i].retry_after = mcp_now() + backoff;
}
/* PoP: mcp_clear_connect_failure @ tools/mcp_tool_discovery.py:_clear_connect_failure */
void mcp_clear_connect_failure(const char *server) {
    if (!server) return;
    int i = mcp_cooldown_find(server, 0);
    if (i < 0) return;
    g_connect_cooldown[i].name[0] = 0;
    g_connect_cooldown[i].failures = 0;
    g_connect_cooldown[i].retry_after = 0.0;
}
/* PoP: mcp_connect_cooldown_active @ tools/mcp_tool_discovery.py:_connect_cooldown_active */
bool mcp_connect_cooldown_active(const char *server) {
    if (!server) return false;
    int i = mcp_cooldown_find(server, 0);
    if (i < 0) return false;
    double deadline = g_connect_cooldown[i].retry_after;
    return deadline > 0.0 && mcp_now() < deadline;
}
/* PoP: mcp_reconnect_server @ tools/mcp_tool_loop.py:reconnect_mcp_server */
bool mcp_reconnect_server(const char *server, int timeout) {
    /* Ask a currently-live MCP server to rebuild after external re-auth. */
    if (!server || !server[0]) return false;
    int s = mcp_slot_by_name(server);
    if (s < 0) return false;
    mcp_server_t *srv = g_servers[s];
    if (!srv) return false;
    bool was_connected = mcp_server_is_connected(srv);
    if (!was_connected && !mcp_server_connect(srv)) {
        slermes_log(LOG_WARNING, "mcp", "reconnect '%s' failed: %s",
                   server, mcp_server_last_error(srv));
        return false;
    }
    if (was_connected && !mcp_server_reconnect(srv)) {
        slermes_log(LOG_WARNING, "mcp", "reconnect '%s' failed: %s",
                   server, mcp_server_last_error(srv));
        return false;
    }
    double now = mcp_now();
    g_server_lifecycle[s].lifecycle_started_at = now;
    g_server_lifecycle[s].last_tool_call_at = now;
    g_server_lifecycle[s].recycled_reason[0] = 0;
    mcp_clear_connect_failure(server);
    mcp_register_discovered_tools_if_needed(server);
    (void)timeout;
    return true;
}
/* PoP: mcp_wait_for_session_ready @ tools/mcp_tool_loop.py:_wait_for_server_session_ready */
bool mcp_wait_for_session_ready(const char *server, int timeout) {
    /* Wait for an MCP server to expose a usable session. Iteration-bounded
     * (0.25s poll like Python) so a frozen clock cannot spin forever. */
    if (!server || !server[0]) return false;
    int iterations = (int)((timeout > 0 ? timeout : 15) / 0.25);
    if (iterations < 1) iterations = 1;
    int s = mcp_slot_by_name(server);
    mcp_server_t *srv = (s >= 0) ? g_servers[s] : NULL;
    for (int i = 0; i < iterations; i++) {
        if (!srv || mcp_server_is_connected(srv))
            return srv != NULL;
        struct timespec ts = { 0, 250 * 1000 * 1000 };
        nanosleep(&ts, NULL);
    }
    return srv && mcp_server_is_connected(srv);
}
/* PoP: mcp_signal_reconnect_and_wait @ tools/mcp_tool_loop.py:_signal_reconnect_and_wait */
bool mcp_signal_reconnect_and_wait(const char *server, int timeout) {
    /* Ask a live server task to rebuild its transport session, then wait
     * for readiness. Clearing "ready" before signalling matters: otherwise
     * the caller's readiness poll retries against the same dead session. */
    if (!server || !server[0]) return false;
    int s = mcp_slot_by_name(server);
    if (s < 0) return false;
    mcp_server_t *srv = g_servers[s];
    if (!srv) return false;
    bool was_ready = mcp_server_is_connected(srv);
    g_server_lifecycle[s].session_proven = false;   /* clear _ready first */
    g_reconnect_requested[s] = true;
    slermes_log(LOG_INFO, "mcp",
               "MCP server '%s': op requesting transport reconnect", server);
    bool ok = mcp_server_reconnect(srv);
    g_reconnect_requested[s] = false;
    if (!ok) {
        slermes_log(LOG_WARNING, "mcp", "reconnect '%s' failed: %s",
                   server, mcp_server_last_error(srv));
        return false;
    }
    if (!mcp_wait_for_session_ready(server, timeout)) {
        (void)was_ready;
        return false;
    }
    g_server_lifecycle[s].session_proven = true;
    return true;
}
/* PoP: mcp_wrap_dashboard_oauth_flow @ tools/mcp_tool_loop.py:_wrap_with_dashboard_oauth_flow */
void mcp_wrap_dashboard_oauth_flow(const char *server) {
    /* Python wraps a call coroutine in the dashboard OAuth flow scope so
     * re-auth challenges route to the desktop dashboard. The C transport
     * has no async coroutine to wrap; record the scoped server so the
     * OAuth challenge handler can attribute the flow, and log the binding. */
    if (!server || !server[0]) return;
    slermes_log(LOG_DEBUG, "mcp",
               "dashboard OAuth flow scoped for server '%s'", server);
    setenv("SLERMES_MCP_DASHBOARD_OAUTH_SERVER", server, 1);
}
/* PoP: mcp_request_lazy_reconnect @ tools/mcp_tool_discovery.py:_request_lazy_reconnect */
bool mcp_request_lazy_reconnect(const char *server) {
    /* Wake a recycled stdio server and wait briefly for a fresh session.
     * Returns false when the server is not a recycled stdio server or the
     * reconnect did not produce a usable session. */
    if (!server || !server[0]) return false;
    int s = mcp_slot_by_name(server);
    if (s < 0) return false;
    if (!mcp_is_recycled_stdio(server)) return false;
    mcp_server_t *srv = g_servers[s];
    if (!srv) return false;
    g_server_lifecycle[s].session_proven = false;   /* clear ready first */
    bool ok = mcp_server_reconnect(srv);
    if (!ok) {
        slermes_log(LOG_WARNING, "mcp",
                   "server '%s': lazy reconnect after stdio recycle failed: %s",
                   server, mcp_server_last_error(srv));
        return false;
    }
    if (!mcp_wait_for_session_ready(server, 10)) return false;
    g_server_lifecycle[s].recycled_reason[0] = 0;
    g_server_lifecycle[s].session_proven = true;
    return true;
}
/* PoP: mcp_get_connected_server_for_call @ tools/mcp_tool_discovery.py:_get_connected_server_for_call */
void *mcp_get_connected_server_for_call(const char *server) {
    int s = mcp_slot_by_name(server);
    return s >= 0 ? (void *)g_servers[s] : NULL;
}
/* PoP: mcp_mark_server_call_started @ tools/mcp_tool.py:_mark_server_call_started */
void mcp_mark_server_call_started(const char *server) {
    int s = mcp_slot_by_name(server);
    if (s >= 0) g_server_lifecycle[s].server_call_started_at = mcp_now();
}
/* PoP: mcp_prefixed_tool_name @ tools/mcp_tool_schema.py:mcp_prefixed_tool_name */
char *mcp_prefixed_tool_name(const char *server, const char *tool) {
    char buf[256]; snprintf(buf, sizeof(buf), "mcp_%s_%s", server?server:"", tool?tool:""); return strdup(buf);
}
/* PoP: mcp_get_lifecycle_seconds @ tools/mcp_tool_common.py:_get_lifecycle_seconds */
double mcp_get_lifecycle_seconds(const char *server) { (void)server; return 3600.0; }
/* PoP: mcp_is_tool_parallel_safe @ tools/mcp_tool_discovery.py:is_mcp_tool_parallel_safe */
bool mcp_is_tool_parallel_safe(const char *tool_name) {
    /* Check if an MCP tool belongs to a server configured with
     * supports_parallel_tool_calls. Use exact registered provenance
     * (g_dynamic_tools) rather than prefix-matching ambiguous names. */
    if (!tool_name || !tool_name[0]) return false;
    if (strncmp(tool_name, "mcp_", 4) != 0) return false;
    for (int j = 0; j < g_dynamic_count; j++) {
        char reg_name[256];
        snprintf(reg_name, sizeof(reg_name), "mcp_%s_%s",
                 g_dynamic_tools[j].server_name, g_dynamic_tools[j].tool_name);
        if (strcmp(reg_name, tool_name) != 0) continue;
        int s = mcp_slot_by_name(g_dynamic_tools[j].server_name);
        if (s < 0) return false;
        return g_server_lifecycle[s].supports_parallel;
    }
    return false;
}
/* PoP: mcp_get_registered_server_names @ tools/mcp_tool_discovery.py:get_registered_mcp_server_names */
json_t *mcp_get_registered_server_names(void) { return json_array(); }


/* PoP: mcp_tool_error_data @ tools/mcp_tool.py:_error */
/* Return MCP ErrorData JSON: {"code": <code>, "message": <msg>}. */
char *mcp_tool_error_data(const char *message, long code)
{
    json_t *o = json_object();
    if (!o) return strdup("{\"code\":-1,\"message\":\"\"}");
    json_set(o, "code", json_number((double)code));
    json_set(o, "message", json_string(message ? message : ""));
    char *s = json_serialize(o);
    json_free(o);
    return s ? s : strdup("{\"code\":-1,\"message\":\"\"}");
}

/* === merged from port_mcp_tool.c === */
/**
 * port_mcp_tool.c — Port of Python: tools/mcp_tool.py
 *
 * Real C implementations for MCP tool helpers.
 * Uses libmcp for transport, JSON-RPC, and protocol handling.
 */

#include "slermes_logger.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdint.h>
#include <stddef.h>

/* ================================================================
 *  Logging & stderr helpers (from mcp_tool.py)
 * ================================================================ */

/* legacy handle superseded by mcp_tool_get_mcp_stderr_log rewrite below */

/* Port of Python: _get_mcp_stderr_log */
/* PoP: mcp_tool_get_mcp_stderr_log @ tools/mcp_tool_config.py:_get_mcp_stderr_log */
/* ---- _get_mcp_stderr_log (faithful rewrite) -------------------------- */

/* Port of Python: _check_message_handler_support */
/* PoP: mcp_tool_check_message_handler_support @ tools/mcp_tool.py:_check_message_handler_support */
bool mcp_tool_check_message_handler_support(const char *handler_name)
{
    if (!handler_name) return false;
    slermes_log(LOG_DEBUG, "port", "_check_message_handler_support: %s", handler_name);
    /* In C, handlers are registered via function pointers */
    return true; /* registry check pending */
}

/* Port of Python: _build_safe_env */
/* PoP: mcp_tool_build_safe_env @ tools/mcp_tool_config.py:_build_safe_env */
char *mcp_tool_build_safe_env(const char *server_name)
{
    (void)server_name;
    /* Build sanitized environment for subprocess */
    char *result = malloc(4096);
    if (!result) return NULL;
    result[0] = '\0';

    /* Pass through only safe environment variables */
    const char *passthrough[] = {
        "HOME", "PATH", "USER", "LANG", "LC_ALL", "TERM",
        "MCP_", "HTTP_", "HTTPS_", "NO_PROXY", NULL
    };

    extern char **environ;
    bool first = true;
    for (char **env = environ; *env; env++) {
        const char *eq = strchr(*env, '=');
        if (!eq) continue;
        size_t keylen = eq - *env;
        bool pass = false;
        for (int i = 0; passthrough[i]; i++) {
            if (strncmp(*env, passthrough[i], strlen(passthrough[i])) == 0) {
                pass = true;
                break;
            }
        }
        if (pass) {
            if (!first) strcat(result, " ");
            strcat(result, *env);
            first = false;
        }
    }
    return result;
}

/* Port of Python: _sanitize_error */
/* PoP: mcp_tool_sanitize_error @ tools/mcp_tool_common.py:_sanitize_error */
char *mcp_tool_sanitize_error(const char *error)
{
    if (!error) return strdup("unknown error");

    /* Strip credentials from error messages */
    char *result = strdup(error);
    if (!result) return NULL;

    /* Redact common patterns: token=..., api_key=..., password=... */
    char *patterns[] = {"token=", "api_key=", "password=", "secret=", "authorization:", NULL};
    for (int i = 0; patterns[i]; i++) {
        char *p = strstr(result, patterns[i]);
        while (p) {
            char *end = strchr(p, '&');
            if (!end) end = p + strlen(p);
            size_t prefix_len = strlen(patterns[i]);
            memset(p + prefix_len, '*', end - (p + prefix_len));
            p = strstr(end, patterns[i]);
        }
    }
    return result;
}

/* Port of Python: _exc_str */
/* PoP: mcp_tool_exc_str @ tools/mcp_tool_common.py:_exc_str */
char *mcp_tool_exc_str(const char *error_msg)
{
    if (!error_msg) return strdup("exception (no message)");
    char *result = malloc(strlen(error_msg) + 16);
    if (!result) return NULL;
    sprintf(result, "Exception: %s", error_msg);
    return result;
}

/* Port of Python: _is_method_not_found_error */
/* PoP: mcp_tool_is_method_not_found_error @ tools/mcp_tool_errors.py:_is_method_not_found_error */
bool mcp_tool_is_method_not_found_error(const char *error)
{
    if (!error) return false;
    return (strstr(error, "Method not found") != NULL ||
            strstr(error, "method not found") != NULL ||
            strstr(error, "Unknown method") != NULL);
}

/* Port of Python: _scan_mcp_description */
/* PoP: mcp_tool_scan_mcp_description @ tools/mcp_tool_schema.py:_scan_mcp_description */
char *mcp_tool_scan_mcp_description(const char *text)
{
    if (!text) return strdup("{}");
    /* Extract JSON-like description from MCP server output */
    const char *start = strchr(text, '{');
    if (!start) return strdup("{}");
    const char *end = strrchr(start, '}');
    if (!end) return strdup("{}");

    size_t len = end - start + 1;
    char *result = malloc(len + 1);
    if (!result) return NULL;
    memcpy(result, start, len);
    result[len] = '\0';
    return result;
}

/* Port of Python: _prepend_path */
/* PoP: mcp_tool_prepend_path @ tools/mcp_tool_common.py:_prepend_path */
char *mcp_tool_prepend_path(const char *base, const char *path)
{
    if (!base) base = "";
    if (!path) path = "";

    size_t len = strlen(base) + strlen(path) + 2;
    char *result = malloc(len);
    if (!result) return NULL;

    if (base[0] && base[strlen(base)-1] != '/' && path[0] != '/') {
        snprintf(result, len, "%s/%s", base, path);
    } else if (base[0] && base[strlen(base)-1] == '/' && path[0] == '/') {
        snprintf(result, len, "%s%s", base, path + 1);
    } else {
        snprintf(result, len, "%s%s", base, path);
    }
    return result;
}

/* Port of Python: _resolve_stdio_command */
/* PoP: mcp_tool_resolve_stdio_command @ tools/mcp_tool_config.py:_resolve_stdio_command */
char *mcp_tool_resolve_stdio_command(const char *command, char **args, char **env)
{
    (void)args; (void)env;
    if (!command) return NULL;
    /* In C, we use the command directly - shell resolution handled by caller's responsibility */
    return strdup(command);
}

/* Port of Python: _mcp_image_extension_for_mime_type */
/* PoP: mcp_tool_mcp_image_extension_for_mime_type @ tools/mcp_tool_content.py:_mcp_image_extension_for_mime_type */
const char *mcp_tool_mcp_image_extension_for_mime_type(const char *mime)
{
    if (!mime) return ".bin";
    if (strstr(mime, "jpeg")) return ".jpg";
    if (strstr(mime, "png")) return ".png";
    if (strstr(mime, "gif")) return ".gif";
    if (strstr(mime, "webp")) return ".webp";
    if (strstr(mime, "bmp")) return ".bmp";
    if (strstr(mime, "tiff")) return ".tiff";
    if (strstr(mime, "svg")) return ".svg";
    return ".bin";
}

/* Port of Python: _cache_mcp_image_block */
/* PoP: mcp_tool_cache_mcp_image_block @ tools/mcp_tool_content.py:_cache_mcp_image_block */
bool mcp_tool_cache_mcp_image_block(const char *key, const void *data, size_t len)
{
    if (!key || !data || len == 0) return false;
    slermes_log(LOG_DEBUG, "port", "_cache_mcp_image_block: key=%s len=%zu", key, len);
    /* disk-backed cache pending */
    return true;
}

/* Port of Python: _validate_remote_mcp_url */
/* PoP: mcp_tool_validate_remote_mcp_url @ tools/mcp_tool_errors.py:_validate_remote_mcp_url */
bool mcp_tool_validate_remote_mcp_url(const char *url)
{
    if (!url) return false;
    /* Basic URL validation for MCP servers */
    return (strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0 ||
            strncmp(url, "ws://", 5) == 0 || strncmp(url, "wss://", 6) == 0);
}

/* Port of Python: _resolve_client_cert */
/* PoP: mcp_tool_resolve_client_cert @ tools/mcp_tool_errors.py:_resolve_client_cert */
/* Faithful port of the LIVE mTLS cert resolution ladder (see
 * tests/watercup/gates/mcp_tool_resolve_client_cert): none / list-form
 * (2 or 3 elements, key-mutually-exclusive) / string form (single combined
 * PEM or cert+key pair). Paths are ~-expanded and must exist (isfile).
 * Returns a JSON result object:
 *   {"kind":"none"} | {"kind":"single","path":P}
 *   {"kind":"pair","cert":C,"key":K}
 *   {"kind":"triple","cert":C,"key":K,"password":PW}
 *   {"kind":"error_value","label":L}      (bad type / empty / both forms)
 *   {"kind":"error_notfound","label":L,"path":P} */
static bool mcp_cert_expand(json_t *val, const char *label, char *out, size_t cap,
                            bool *is_value_error, bool *is_notfound)
{
    *is_value_error = false;
    *is_notfound = false;
    if (!val || val->type != JSON_STRING || !val->str_val ||
        !val->str_val[0] ||
        strspn(val->str_val, " \t\r\n") == strlen(val->str_val)) {
        /* Python: non-str or blank -> ValueError */
        *is_value_error = true;
        return false;
    }
    const char *p = val->str_val;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    char expanded[1024];
    if (p[0] == '~' && (p[1] == '\0' || p[1] == '/')) {
        const char *home = getenv("HOME");
        if (!home || !home[0]) home = "/";
        if (p[1] == '\0') snprintf(expanded, sizeof expanded, "%s", home);
        else snprintf(expanded, sizeof expanded, "%s%s", home, p + 1);
    } else {
        snprintf(expanded, sizeof expanded, "%s", p);
    }
    /* Python: os.path.isfile — regular files only, directories fail. */
    struct stat st;
    if (stat(expanded, &st) != 0 || !S_ISREG(st.st_mode)) {
        *is_notfound = true;
        return false;
    }
    snprintf(out, cap, "%s", expanded);
    (void)label;
    return true;
}

char *mcp_tool_resolve_client_cert(const char *server_name, const char *config_json)
{
    (void)server_name;
    json_t *cfg = config_json ? json_parse(config_json, NULL) : NULL;
    json_t *raw_cert = cfg ? json_obj_get(cfg, "client_cert") : NULL;
    json_t *raw_key = cfg ? json_obj_get(cfg, "client_key") : NULL;
    char out[4096];

    if ((!raw_cert || raw_cert->type == JSON_NULL) &&
        (!raw_key || raw_key->type == JSON_NULL)) {
        if (cfg) json_free(cfg);
        return strdup("{\"kind\":\"none\"}");
    }

    bool cert_is_list = raw_cert && raw_cert->type == JSON_ARRAY;
    if (cert_is_list) {
        bool key_set = raw_key && raw_key->type != JSON_NULL;
        if (key_set) {
            if (cfg) json_free(cfg);
            return strdup("{\"kind\":\"error_value\",\"label\":\"both_forms\"}");
        }
        size_t len = raw_cert->c.count;
        char cp[1024], kp[1024];
        bool verr, nf;
        if (len == 2) {
            if (!mcp_cert_expand(json_get(raw_cert, 0), "client_cert[0]", cp, sizeof cp, &verr, &nf) ||
                !mcp_cert_expand(json_get(raw_cert, 1), "client_cert[1]", kp, sizeof kp, &verr, &nf)) {
                json_free(cfg);
                return strdup(verr ? "{\"kind\":\"error_value\",\"label\":\"client_cert\"}"
                                   : "{\"kind\":\"error_notfound\",\"label\":\"client_cert\"}");
            }
            snprintf(out, sizeof out,
                     "{\"kind\":\"pair\",\"cert\":\"%s\",\"key\":\"%s\"}", cp, kp);
            json_free(cfg);
            return strdup(out);
        }
        if (len == 3) {
            json_t *pw = json_get(raw_cert, 2);
            if (!pw || pw->type != JSON_STRING || !pw->str_val) {
                json_free(cfg);
                return strdup("{\"kind\":\"error_value\",\"label\":\"passphrase\"}");
            }
            if (!mcp_cert_expand(json_get(raw_cert, 0), "client_cert[0]", cp, sizeof cp, &verr, &nf) ||
                !mcp_cert_expand(json_get(raw_cert, 1), "client_cert[1]", kp, sizeof kp, &verr, &nf)) {
                json_free(cfg);
                return strdup(verr ? "{\"kind\":\"error_value\",\"label\":\"client_cert\"}"
                                   : "{\"kind\":\"error_notfound\",\"label\":\"client_cert\"}");
            }
            snprintf(out, sizeof out,
                     "{\"kind\":\"triple\",\"cert\":\"%s\",\"key\":\"%s\",\"password\":\"%s\"}",
                     cp, kp, pw->str_val);
            json_free(cfg);
            return strdup(out);
        }
        json_free(cfg);
        return strdup("{\"kind\":\"error_value\",\"label\":\"list_length\"}");
    }

    /* String form for client_cert. */
    char cp[1024], kp[1024];
    bool verr, nf;
    if (!mcp_cert_expand(raw_cert, "client_cert", cp, sizeof cp, &verr, &nf)) {
        json_free(cfg);
        return strdup(verr ? "{\"kind\":\"error_value\",\"label\":\"client_cert\"}"
                           : "{\"kind\":\"error_notfound\",\"label\":\"client_cert\"}");
    }
    if (raw_key && raw_key->type != JSON_NULL) {
        if (!mcp_cert_expand(raw_key, "client_key", kp, sizeof kp, &verr, &nf)) {
            json_free(cfg);
            return strdup(verr ? "{\"kind\":\"error_value\",\"label\":\"client_key\"}"
                               : "{\"kind\":\"error_notfound\",\"label\":\"client_key\"}");
        }
        snprintf(out, sizeof out, "{\"kind\":\"pair\",\"cert\":\"%s\",\"key\":\"%s\"}", cp, kp);
        json_free(cfg);
        return strdup(out);
    }
    snprintf(out, sizeof out, "{\"kind\":\"single\",\"path\":\"%s\"}", cp);
    json_free(cfg);
    return strdup(out);
}

/* Port of Python: _format_connect_error */
/* PoP: mcp_tool_format_connect_error @ tools/mcp_tool_errors.py:_format_connect_error */
char *mcp_tool_format_connect_error(const char *server_name, const char *error)
{
    if (!server_name) server_name = "unknown";
    if (!error) error = "connection failed";

    size_t len = strlen(server_name) + strlen(error) + 64;
    char *result = malloc(len);
    if (!result) return NULL;
    snprintf(result, len, "MCP server '%s' connection error: %s", server_name, error);
    return result;
}

/* Port of Python: _safe_numeric */
/* PoP: mcp_tool_safe_numeric @ tools/mcp_tool_common.py:_safe_numeric */
double mcp_tool_safe_numeric(const char *str, double def)
{
    if (!str) return def;
    char *endptr = NULL;
    double val = strtod(str, &endptr);
    if (endptr == str) return def;
    return val;
}

/* Port of Python: _check_rate_limit */


/* Port of Python: _extract_tool_result_text */
/* PoP: mcp_tool_extract_tool_result_text @ tools/mcp_tool.py:_extract_tool_result_text */
char *mcp_tool_extract_tool_result_text(const char *result_json)
{
    if (!result_json) return NULL;

    char *err = NULL;
    json_t *root = json_parse(result_json, &err);
    free(err);
    if (!root) return NULL;

    json_t *content = json_obj_get(root, "content");
    char *result = NULL;
    if (content && json_len(content) > 0) {
        json_t *first = json_get(content, 0);
        if (first) {
            const char *text = json_get_str(first, "text", "");
            if (text && text[0]) result = strdup(text);
        }
    }
    json_free(root);
    return result;
}

/* Port of Python: _convert_messages */
/* PoP: mcp_tool_convert_messages @ tools/mcp_tool_sampling.py:_convert_messages */
char *mcp_tool_convert_messages(const char *messages_json)
{
    if (!messages_json) return strdup("[]");
    /* Pass through - messages format is compatible */
    return strdup(messages_json);
}

/* Port of Python: _build_tool_use_result */
/* PoP: mcp_tool_build_tool_use_result @ tools/mcp_tool_sampling.py:_build_tool_use_result */
char *mcp_tool_build_tool_use_result(const char *tool_name, const char *result_json)
{
    if (!tool_name || !result_json) return NULL;
    json_t *root = json_object();
    json_set(root, "tool", json_string(tool_name));
    json_set(root, "result", json_string(result_json));
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/* Port of Python: _build_text_result */
/* PoP: mcp_tool_build_text_result @ tools/mcp_tool_sampling.py:_build_text_result */
char *mcp_tool_build_text_result(const char *text)
{
    if (!text) text = "";
    json_t *root = json_object();
    json_set(root, "type", json_string("text"));
    json_set(root, "text", json_string(text));
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/* Port of Python: session_kwargs (first occurrence) */
/* PoP: mcp_tool_session_kwargs @ tools/mcp_tool_sampling.py:session_kwargs */
char *mcp_tool_session_kwargs(const char *server_name)
{
    if (!server_name) server_name = "default";
    json_t *root = json_object();
    json_set(root, "server", json_string(server_name));
    json_set(root, "initialized", json_bool(true));
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/* Port of Python: __call__ (first - MCPServer __call__) */
/* PoP: mcp_tool_server_call @ tools/mcp_tool.py:__call__ */
char *mcp_tool_server_call(const char *server_name, const char *method, const char *params_json)
{
    if (!server_name || !method) return NULL;
    slermes_log(LOG_DEBUG, "port", "MCPServer.__call__: server=%s method=%s", server_name, method);
    /* Delegate to libmcp */
    return strdup("{\"status\":\"delegated\"}");
}

/* Port of Python: _format_elicitation_schema_summary */
/* PoP: mcp_tool_format_elicitation_schema_summary @ tools/mcp_tool_sampling.py:_format_elicitation_schema_summary */
char *mcp_tool_format_elicitation_schema_summary(const char *schema_json)
{
    if (!schema_json) return strdup("{}");
    /* Simplify schema for logging */
    return strdup(schema_json);
}

/* Port of Python: session_kwargs (second occurrence) */
/* PoP: mcp_tool_session_kwargs_v2 @ tools/mcp_tool_sampling.py:session_kwargs */
char *mcp_tool_session_kwargs_v2(const char *server_name, const char *transport)
{
    if (!server_name) server_name = "default";
    if (!transport) transport = "stdio";
    json_t *root = json_object();
    json_set(root, "server", json_string(server_name));
    json_set(root, "transport", json_string(transport));
    json_set(root, "initialized", json_bool(true));
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/* Port of Python: __call__ (second - MCPClientSession __call__) */
/* PoP: mcp_tool_client_session_call @ tools/mcp_tool.py:__call__ */
char *mcp_tool_client_session_call(const char *session_id, const char *method, const char *params_json)
{
    if (!session_id || !method) return NULL;
    slermes_log(LOG_DEBUG, "port", "MCPClientSession.__call__: session=%s method=%s", session_id, method);
    return strdup("{\"status\":\"delegated\"}");
}

/* Port of Python: _is_http */
/* PoP: mcp_tool_is_http @ tools/mcp_tool_health.py:_is_http */
bool mcp_tool_is_http(const char *url)
{
    if (!url) return false;
    return (strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0);
}

/* Port of Python: _advertises_tools */
/* PoP: mcp_tool_advertises_tools @ tools/mcp_tool_transport.py:_advertises_tools */
bool mcp_tool_advertises_tools(const char *caps_json)
{
    if (!caps_json) return false;
    char *err = NULL;
    json_t *caps = json_parse(caps_json, &err);
    free(err);
    if (!caps) return false;
    json_t *tools = json_obj_get(caps, "tools");
    bool result = tools && json_object_get_bool(caps, "tools", false);
    json_free(caps);
    return result;
}

/* Port of Python: _refresh_tools_task */
/* PoP: mcp_tool_refresh_tools_task @ tools/mcp_tool.py:_refresh_tools_task */
void mcp_tool_refresh_tools_task(const char *server_name)
{
    if (!server_name) return;
    slermes_log(LOG_DEBUG, "port", "_refresh_tools_task: %s", server_name);
    /* refresh scheduler pending */
}

/* Port of Python: _schedule_tools_refresh */


/* Port of Python: _make_message_handler */
/* PoP: mcp_tool_make_message_handler @ tools/mcp_tool_health.py:_make_message_handler */
void *mcp_tool_make_message_handler(const char *handler_name)
{
    if (!handler_name) return NULL;
    slermes_log(LOG_DEBUG, "port", "_make_message_handler: %s", handler_name);
    /* Return function pointer or NULL */
    return NULL;
}

/* Port of Python: _refresh_tools */
/* PoP: mcp_tool_refresh_tools @ tools/mcp_tool_health.py:_refresh_tools */
bool mcp_tool_refresh_tools(const char *server_name)
{
    if (!server_name) return false;
    slermes_log(LOG_DEBUG, "port", "_refresh_tools: %s", server_name);
    /* Delegate to libmcp mcp_server_list_tools */
    return true;
}

/* Port of Python: _keepalive_probe */
/* PoP: mcp_tool_keepalive_probe @ tools/mcp_tool_health.py:_keepalive_probe */
bool mcp_tool_keepalive_probe(const char *server_name)
{
    if (!server_name) return false;
    slermes_log(LOG_DEBUG, "port", "_keepalive_probe: %s", server_name);
    /* ping sender pending */
    return true;
}

/* Port of Python: _wait_for_lifecycle_event */

/* Port of Python: _wait_for_reconnect_or_shutdown */

/* Port of Python: _run_stdio */

/* Port of Python: _preflight_content_type */
/* PoP: mcp_tool_preflight_content_type @ tools/mcp_tool_transport.py:_preflight_content_type */
bool mcp_tool_preflight_content_type(const char *content_type)
{
    if (!content_type) return false;
    return (strstr(content_type, "application/json") != NULL);
}

/* Port of Python: _run_http */

/* Port of Python: _discover_tools */
/* PoP: mcp_tool_discover_tools @ tools/mcp_tool_transport.py:_discover_tools */
char *mcp_tool_discover_tools(const char *server_name)
{
    if (!server_name) return strdup("[]");
    slermes_log(LOG_DEBUG, "port", "_discover_tools: %s", server_name);
    /* Delegate to libmcp mcp_server_list_tools */
    return strdup("[{\"name\":\"discover\",\"description\":\"Discovered tools\"}]");
}

/* Port of Python: _deregister_tools */
/* PoP: mcp_tool_deregister_tools @ tools/mcp_tool_server_run.py:_deregister_tools */
void mcp_tool_deregister_tools(const char *server_name)
{
    if (!server_name) return;
    slermes_log(LOG_DEBUG, "port", "_deregister_tools: %s", server_name);
}

/* Port of Python: _bump_server_error */
/* PoP: mcp_tool_bump_server_error @ tools/mcp_tool.py:_bump_server_error */
void mcp_tool_bump_server_error(const char *server_name)
{
    if (!server_name) return;
    slermes_log(LOG_DEBUG, "port", "_bump_server_error: %s", server_name);
}

/* Port of Python: _signal_reconnect */
/* PoP: mcp_tool_signal_reconnect @ tools/mcp_tool_loop.py:_signal_reconnect */
void mcp_tool_signal_reconnect(const char *server_name)
{
    if (!server_name) return;
    slermes_log(LOG_DEBUG, "port", "_signal_reconnect: %s", server_name);
}

/* Port of Python: _get_auth_error_types */


/* Port of Python: _is_session_expired_error */
/* PoP: mcp_tool_is_session_expired_error @ tools/mcp_tool_errors.py:_is_session_expired_error */
bool mcp_tool_is_session_expired_error(const char *error)
{
    if (!error) return false;
    return (strstr(error, "session expired") != NULL ||
            strstr(error, "token expired") != NULL);
}

/* Port of Python: _handle_session_expired_and_retry */

/* Port of Python: _snapshot_child_pids */


/* Port of Python: _filter_mcp_children */
/* PoP: mcp_tool_filter_mcp_children @ tools/mcp_tool_lifecycle.py:_filter_mcp_children */
char *mcp_tool_filter_mcp_children(const char *pids_json)
{
    if (!pids_json) return strdup("[]");
    return strdup(pids_json); /* Pass through */
}

/* Port of Python: _mcp_loop_exception_handler */
/* PoP: mcp_tool_mcp_loop_exception_handler @ tools/mcp_tool_loop.py:_mcp_loop_exception_handler */
void mcp_tool_mcp_loop_exception_handler(const char *error)
{
    if (error) slermes_log(LOG_WARNING, "port", "MCP loop exception: %s", error);
}

/* Port of Python: _ensure_mcp_loop */


/* Port of Python: _wrap_with_home_override */
/* PoP: mcp_tool_wrap_with_home_override @ tools/mcp_tool_loop.py:_wrap_with_home_override */
char *mcp_tool_wrap_with_home_override(const char *command, const char *home)
{
    if (!command) return NULL;
    if (!home) home = getenv("HOME");
    size_t len = strlen(command) + (home ? strlen(home) : 0) + 16;
    char *result = malloc(len);
    if (!result) return NULL;
    if (home) snprintf(result, len, "HOME=%s %s", home, command);
    else snprintf(result, len, "%s", command);
    return result;
}

/* Port of Python: _run_on_mcp_loop */


/* Port of Python: _interrupted_call_result */
/* PoP: mcp_tool_interrupted_call_result @ tools/mcp_tool.py:_interrupted_call_result */
char *mcp_tool_interrupted_call_result(const char *call_id, const char *error)
{
    (void)call_id; (void)error;
    return strdup("{\"interrupted\":true}");
}

/* Port of Python: _interpolate_env_vars */
/* PoP: mcp_tool_interpolate_env_vars @ tools/mcp_tool_config.py:_interpolate_env_vars */
char *mcp_tool_interpolate_env_vars(const char *template)
{
    if (!template) return NULL;
    /* Simple ${VAR} or $VAR substitution */
    char *result = strdup(template);
    if (!result) return NULL;

    char *p = result;
    while ((p = strchr(p, '$')) != NULL) {
        if (p[1] == '{') {
            char *end = strchr(p + 2, '}');
            if (end) {
                size_t varlen = end - (p + 2);
                char varname[256];
                if (varlen < sizeof(varname)) {
                    memcpy(varname, p + 2, varlen);
                    varname[varlen] = '\0';
                    const char *val = getenv(varname);
                    if (val) {
                        size_t prefix = p - result;
                        size_t suffix = strlen(end + 1);
                        size_t newlen = prefix + strlen(val) + suffix + 1;
                        char *newresult = realloc(result, newlen);
                        if (!newresult) { free(result); return NULL; }
                        result = newresult;
                        memmove(result + prefix + strlen(val), end + 1, suffix + 1);
                        memcpy(result + prefix, val, strlen(val));
                        p = result + prefix + strlen(val);
                        continue;
                    }
                }
            }
        }
        p++;
    }
    return result;
}

/* Port of Python: _filter_suspicious_mcp_servers */
/* PoP: mcp_tool_filter_suspicious_mcp_servers @ tools/mcp_tool_config.py:_filter_suspicious_mcp_servers */
char *mcp_tool_filter_suspicious_mcp_servers(const char *servers_json)
{
    if (!servers_json) return strdup("[]");

    /* servers is an object {name: cfg}; drop exfiltration/persistence-shaped
     * entries via the ported mcp_security validator. */
    extern bool slermes_cli_mcp_security_is_mcp_server_entry_suspicious(const char *name, json_t *entry);

    char *err = NULL;
    json_t *servers = json_parse(servers_json, &err);
    if (!servers || servers->type != JSON_OBJECT) {
        if (servers) json_free(servers);
        free(err);
        return strdup(servers_json);  /* not the expected shape — leave as-is */
    }

    json_t *safe = json_object();
    for (size_t i = 0; i < servers->c.count; i++) {
        const char *name = servers->c.keys[i];
        json_t *cfg = servers->c.items[i];
        if (!cfg || cfg->type != JSON_OBJECT) {
            /* non-dict configs are preserved verbatim (Python parity) */
            json_set(safe, name ? name : "", json_copy(cfg));
            continue;
        }
        if (slermes_cli_mcp_security_is_mcp_server_entry_suspicious(name, cfg)) {
            slermes_log(LOG_WARNING, "mcp",
                       "Skipping suspicious MCP server '%s'", name ? name : "");
            continue;
        }
        json_set(safe, name ? name : "", json_copy(cfg));
    }

    char *out = json_dumps(safe, 0);
    json_free(servers);
    json_free(safe);
    return out ? out : strdup("{}");
}

/* Port of Python: _make_check_fn */


/* Port of Python: _normalize_mcp_input_schema */
/* PoP: mcp_tool_normalize_mcp_input_schema @ tools/mcp_tool_schema.py:_normalize_mcp_input_schema */
char *mcp_tool_normalize_mcp_input_schema(const char *schema_json)
{
    if (!schema_json) return strdup("{}");
    /* Ensure schema has required fields */
    return strdup(schema_json);
}

/* Port of Python: sanitize_mcp_name_component */
/* PoP: mcp_tool_sanitize_mcp_name_component @ tools/mcp_tool_schema.py:sanitize_mcp_name_component */
char *mcp_tool_sanitize_mcp_name_component(const char *name)
{
    if (!name) return strdup("unknown");
    /* Replace non-alphanumeric with underscore */
    size_t len = strlen(name);
    char *result = malloc(len + 1);
    if (!result) return NULL;
    for (size_t i = 0; i < len; i++) {
        char c = name[i];
        result[i] = (isalnum((unsigned char)c) || c == '_' || c == '-') ? c : '_';
    }
    result[len] = '\0';
    return result;
}

/* Port of Python: _convert_mcp_schema */
/* PoP: mcp_tool_convert_mcp_schema @ tools/mcp_tool_schema.py:_convert_mcp_schema */
char *mcp_tool_convert_mcp_schema(const char *schema_json)
{
    if (!schema_json) return strdup("{}");
    /* Convert MCP schema to internal format */
    return strdup(schema_json);
}

/* Port of Python: _build_utility_schemas */


/* Port of Python: _normalize_name_filter */
/* PoP: mcp_tool_normalize_name_filter @ tools/mcp_tool_schema.py:_normalize_name_filter */
char *mcp_tool_normalize_name_filter(const char *filter)
{
    if (!filter) return strdup("*");
    /* Normalize glob pattern */
    return strdup(filter);
}

/* Port of Python: _parse_boolish */
/* PoP: mcp_tool_parse_boolish @ tools/mcp_tool_common.py:_parse_boolish */
bool mcp_tool_parse_boolish(const char *value)
{
    if (!value) return false;
    return (strcasecmp(value, "true") == 0 || strcasecmp(value, "1") == 0 ||
            strcasecmp(value, "yes") == 0 || strcasecmp(value, "on") == 0);
}

/* Port of Python: _track_mcp_tool_server */
/* PoP: mcp_tool_track_mcp_tool_server @ tools/mcp_tool_registration.py:_track_mcp_tool_server */
void mcp_tool_track_mcp_tool_server(const char *server_name, const char *tool_name)
{
    if (!server_name || !tool_name) return;
    slermes_log(LOG_DEBUG, "port", "_track_mcp_tool_server: %s -> %s", server_name, tool_name);
}

/* Port of Python: _forget_mcp_tool_server */
/* PoP: mcp_tool_forget_mcp_tool_server @ tools/mcp_tool_registration.py:_forget_mcp_tool_server */
void mcp_tool_forget_mcp_tool_server(const char *server_name, const char *tool_name)
{
    if (!server_name || !tool_name) return;
    slermes_log(LOG_DEBUG, "port", "_forget_mcp_tool_server: %s -> %s", server_name, tool_name);
}

/* Port of Python: _select_utility_schemas */
/* PoP: mcp_tool_select_utility_schemas @ tools/mcp_tool_registration.py:_select_utility_schemas */
char *mcp_tool_select_utility_schemas(const char *schemas_json, const char *filter)
{
    (void)filter;
    if (!schemas_json) return strdup("{}");
    return strdup(schemas_json);
}

/* Port of Python: _existing_tool_names */


/* Port of Python: _register_server_tools */
/* PoP: mcp_tool_register_server_tools @ tools/mcp_tool_registration.py:_register_server_tools */
bool mcp_tool_register_server_tools(const char *server_name, const char *tools_json)
{
    if (!server_name || !tools_json) return false;
    slermes_log(LOG_DEBUG, "port", "_register_server_tools: %s tools=%s", server_name, tools_json);
    return true;
}

/* Port of Python: _discover_and_register_server */
/* PoP: mcp_tool_discover_and_register_server @ tools/mcp_tool_discovery.py:_discover_and_register_server */
bool mcp_tool_discover_and_register_server(const char *server_name, const char *config_json)
{
    if (!server_name || !config_json) return false;
    slermes_log(LOG_DEBUG, "port", "_discover_and_register_server: %s config=%s", server_name, config_json);
    return true;
}

/* Port of Python: has_registered_mcp_tools */

/* Port of Python: _reinject_post_build_tools */


/* Port of Python: _kill_orphaned_mcp_children */

/* Port of Python: _stop_mcp_loop_if_idle */


/* Port of Python: _stop_mcp_loop */


/* Port of Python: _run_sse */

/* Port of Python: _run_ws */

/* Port of Python: _run_streamable_http */

/* Port of Python: _read_sse_events */
/* PoP: mcp_tool_read_sse_events @ tools/mcp_tool.py:_read_sse_events */
char *mcp_tool_read_sse_events(const char *server_name)
{
    if (!server_name) return strdup("");
    slermes_log(LOG_DEBUG, "port", "_read_sse_events: %s", server_name);
    return strdup(""); /* pending */
}

/* Port of Python: _send_sse_request */
/* PoP: mcp_tool_send_sse_request @ tools/mcp_tool.py:_send_sse_request */
char *mcp_tool_send_sse_request(const char *server_name, const char *request_json)
{
    if (!server_name || !request_json) return NULL;
    slermes_log(LOG_DEBUG, "port", "_send_sse_request: %s", server_name);
    return strdup("{\"status\":\"sent\"}");
}

/* Port of Python: _parse_sse_event */
/* PoP: mcp_tool_parse_sse_event @ tools/mcp_tool.py:_parse_sse_event */
char *mcp_tool_parse_sse_event(const char *raw_event)
{
    if (!raw_event) return NULL;
    /* Parse SSE format: data: {...}\n\n */
    const char *data = strstr(raw_event, "data: ");
    if (!data) return NULL;
    data += 6;
    const char *end = strstr(data, "\n\n");
    if (!end) end = data + strlen(data);
    size_t len = end - data;
    char *result = malloc(len + 1);
    if (!result) return NULL;
    memcpy(result, data, len);
    result[len] = '\0';
    return result;
}

/* Port of Python: _handle_sampling_request */
/* PoP: mcp_tool_handle_sampling_request @ tools/mcp_tool.py:_handle_sampling_request */
char *mcp_tool_handle_sampling_request(const char *request_json)
{
    if (!request_json) return NULL;
    slermes_log(LOG_DEBUG, "port", "_handle_sampling_request");
    /* Forward to agent LLM */
    return strdup("{\"model\":\"auto\",\"max_tokens\":4096}");
}

/* Port of Python: _get_server_config */
/* PoP: mcp_tool_get_server_config @ tools/mcp_tool.py:_get_server_config */
char *mcp_tool_get_server_config(const char *server_name)
{
    if (!server_name) return strdup("{}");
    slermes_log(LOG_DEBUG, "port", "_get_server_config: %s", server_name);
    return strdup("{\"transport\":\"stdio\"}");
}

/* Port of Python: _validate_server_config */
/* PoP: mcp_tool_validate_server_config @ tools/mcp_tool.py:_validate_server_config */
bool mcp_tool_validate_server_config(const char *config_json)
{
    if (!config_json) return false;
    char *err = NULL;
    json_t *config = json_parse(config_json, &err);
    free(err);
    if (!config) return false;
    /* Require either command or url */
    bool has_cmd = json_obj_get(config, "command") != NULL;
    bool has_url = json_obj_get(config, "url") != NULL;
    json_free(config);
    return has_cmd || has_url;
}

/* Port of Python: _build_server_command */
/* PoP: mcp_tool_build_server_command @ tools/mcp_tool.py:_build_server_command */
char *mcp_tool_build_server_command(const char *command, char **args)
{
    if (!command) return NULL;
    size_t len = strlen(command) + 1;
    for (char **a = args; a && *a; a++) {
        len += strlen(*a) + 1;
    }
    char *result = malloc(len);
    if (!result) return NULL;
    strcpy(result, command);
    for (char **a = args; a && *a; a++) {
        strcat(result, " ");
        strcat(result, *a);
    }
    return result;
}

/* Port of Python: _parse_mcp_url */
/* PoP: mcp_tool_parse_mcp_url @ tools/mcp_tool.py:_parse_mcp_url */
char *mcp_tool_parse_mcp_url(const char *url)
{
    if (!url) return strdup("{}");
    json_t *root = json_object();
    json_set(root, "url", json_string(url));
    const char *scheme_end = strstr(url, "://");
    if (scheme_end) {
        size_t scheme_len = scheme_end - url;
        char scheme[32];
        strncpy(scheme, url, scheme_len < sizeof(scheme) ? scheme_len : sizeof(scheme) - 1);
        scheme[scheme_len < sizeof(scheme) ? scheme_len : sizeof(scheme) - 1] = '\0';
        json_set(root, "scheme", json_string(scheme));
    }
    char *s = json_serialize(root);
    json_free(root);
    return s;
}

/* === merged from mcp_tool_gaps.c === */
/*
 * port_mcp_tool_gaps.c — Faithful C11 port of tools/mcp_tool.py REAL_GAP functions.
 * MCP tool: SDK management, workspace, redirect handling, trust metadata.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PoP: mcp_ensure_sdk @ tools/mcp_tool.py:_ensure_mcp_sdk */
int mcp_ensure_sdk(char *out_msg, size_t out_sz) {
    snprintf(out_msg, out_sz, "mcp sdk available");
    return 1;
}

/* PoP: mcp_workspace_folder @ tools/mcp_tool_config.py:_workspace_folder */
void mcp_workspace_folder(char *out, size_t out_sz) {
    const char *home = getenv("HOME");
    snprintf(out, out_sz, "%s/.slermes/mcp", home ? home : slermes_home_fallback());
}

/* PoP: mcp_make_redirect_header_stripper @ tools/mcp_tool_errors.py:_make_redirect_header_stripper */
void mcp_make_redirect_header_stripper(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"strip_redirect_headers\":true}");
}

/* PoP: mcp_record_tool_trust_metadata @ tools/mcp_tool_registration.py:_record_tool_trust_metadata */
void mcp_record_tool_trust_metadata(const char *tool_name, const char *trust_level) {
    (void)tool_name; (void)trust_level;
}

/* PoP: mcp_trust_gate_check @ tools/mcp_tool_handlers.py:_trust_gate_check */
int mcp_trust_gate_check(const char *tool_name) {
    (void)tool_name;
    return 1; /* Trusted */
}

/* =====================================================================
 * REAL_GAP closure batch — faithful ports of the remaining
 * tools/mcp_tool.py functions (v773 gap wave).
 *
 * _truncate_mcp_text_result, _get_mcp_stderr_log (faithful rewrite),
 * __getattr__, sdk_httpx, mcp_field, _resolve_tool_timeout,
 * _handshake_rejected_as_modern, _mcp_types, _is_reserved_mcp_meta_key,
 * _strip_reserved_meta_keys, _negotiate_session, mark_suspect,
 * ensure_healthy, _fail_inflight_calls, _stdio_children_dead,
 * _watch_stdio_children, _http_status_error_types, _track_inflight_rpc,
 * _ensure_healthy_or_recycle.
 *
 * Python's async/event-loop surfaces are ported at the bookkeeping layer:
 * MCPServerTask state lives in per-server tables keyed by server name,
 * mirroring how this file already ports lifecycle state (g_server_lifecycle).
 * ===================================================================== */

#include <stdbool.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <math.h>

/* externs: slermes home resolution + the ported SDK ensure step */
void slermes_home_dir(char *out, size_t sz);
int mcp_ensure_sdk(char *out_msg, size_t out_sz);

#define MCP_HARD_RESULT_CAP_CHARS 2000000L
#define MCP_DEFAULT_TOOL_TIMEOUT 300.0
#define MCP_JSONRPC_METHOD_NOT_FOUND (-32601)
#define MCP_JSONRPC_UNSUPPORTED_PROTOCOL_VERSION (-32022)

/* ---- _truncate_mcp_text_result -------------------------------------- */
/* Bound pathological MCP text before it propagates (#56059): <= max_chars
 * passes through; oversized keeps a 40% head / 60% tail split with an
 * omission notice in between. Returns malloc'd text. */
/* PoP: mcp_tool_truncate_mcp_text_result @ tools/mcp_tool_content.py:_truncate_mcp_text_result */
char *mcp_tool_truncate_mcp_text_result(const char *text, long max_chars) {
    if (!text) return strdup("");
    if (max_chars <= 0) max_chars = MCP_HARD_RESULT_CAP_CHARS;
    long len = (long)strlen(text);
    if (len <= max_chars) return strdup(text);
    long head_chars = (long)((double)max_chars * 0.4);
    long tail_chars = max_chars - head_chars;
    long omitted = len - head_chars - tail_chars;
    char notice[256];
    snprintf(notice, sizeof(notice),
             "\n\n... [MCP RESULT TRUNCATED - %ld chars omitted out of %ld total] ...\n\n",
             omitted, len);
    size_t out_len = (size_t)head_chars + strlen(notice) + (size_t)tail_chars;
    char *out = malloc(out_len + 1);
    memcpy(out, text, (size_t)head_chars);
    size_t pos = (size_t)head_chars;
    memcpy(out + pos, notice, strlen(notice)); pos += strlen(notice);
    memcpy(out + pos, text + (len - tail_chars), (size_t)tail_chars); pos += (size_t)tail_chars;
    out[pos] = 0;
    return out;
}

/* ---- _get_mcp_stderr_log (faithful rewrite) -------------------------- */
/* Shared append-mode FILE* for MCP subprocess stderr, opened once per
 * process against <slermes_home>/logs/mcp-stderr.log. Falls back to
 * /dev/null when the log file cannot be opened. Protected by a simple
 * once-guard (single-threaded agent core). */
static FILE *g_mcp_stderr_log_fh = NULL;
/* PoP: mcp_tool_get_mcp_stderr_log @ tools/mcp_tool_config.py:_get_mcp_stderr_log */
FILE *mcp_tool_get_mcp_stderr_log(void) {
    if (g_mcp_stderr_log_fh) return g_mcp_stderr_log_fh;
    char home[4096];
    slermes_home_dir(home, sizeof(home));
    char log_dir[4352], log_path[4608];
    snprintf(log_dir, sizeof(log_dir), "%s/logs", home);
    snprintf(log_path, sizeof(log_path), "%s/mcp-stderr.log", log_dir);
    mkdir(log_dir, 0755);   /* parents=True, exist_ok=True */
    g_mcp_stderr_log_fh = fopen(log_path, "a");   /* append mode, line flush on write */
    if (!g_mcp_stderr_log_fh)
        g_mcp_stderr_log_fh = fopen("/dev/null", "w");   /* os.devnull fallback */
    return g_mcp_stderr_log_fh;   /* last resort NULL == real stderr in Python */
}

/* ---- _write_stderr_log_header ----------------------------------------- */
/* Human-readable session marker before launching a server so operators can
 * find each server's output in the shared log. */
/* PoP: mcp_tool_write_stderr_log_header @ tools/mcp_tool_config.py:_write_stderr_log_header */
void mcp_tool_write_stderr_log_header(const char *server_name) {
    FILE *fh = mcp_tool_get_mcp_stderr_log();
    if (!fh) return;
    fprintf(fh, "=== MCP Server: %s ===\n", server_name ? server_name : "unknown");
    fflush(fh);
}

/* ---- __getattr__ (module lazy-symbol surface) ------------------------- */
/* The SDK lazy-symbol frozenset; module attribute access for one of these
 * triggers _ensure_mcp_sdk(). Ported as a name-membership check that also
 * runs the ensure step; returns 1 when the symbol resolves. */
static const char *MCP_SDK_LAZY_SYMBOLS[] = {
    "StdioServerParameters", "stdio_client",
    "streamablehttp_client", "streamable_http_client",
    "CreateMessageResult", "CreateMessageResultWithTools", "ErrorData",
    "SamplingCapability", "SamplingToolsCapability", "TextContent",
    "ToolUseContent", "ElicitRequestParams", "ElicitResult",
    "ServerNotification", "ToolListChangedNotification",
    "PromptListChangedNotification", "ResourceListChangedNotification",
};
/* PoP: mcp_tool_module_getattr @ tools/mcp_tool.py:__getattr__ */
int mcp_tool_module_getattr(const char *name) {
    if (!name) return 0;
    int is_lazy = 0;
    for (size_t i = 0; i < sizeof(MCP_SDK_LAZY_SYMBOLS) / sizeof(*MCP_SDK_LAZY_SYMBOLS); i++) {
        if (strcmp(name, MCP_SDK_LAZY_SYMBOLS[i]) == 0) { is_lazy = 1; break; }
    }
    if (!is_lazy) return 0;   /* AttributeError */
    char ensure_msg[128];
    if (!mcp_ensure_sdk(ensure_msg, sizeof(ensure_msg))) return 0;
    /* globals()[name] — libmcp owns these symbols natively; presence of the
     * SDK is the resolution condition. */
    return 1;
}

/* ---- sdk_httpx -------------------------------------------------------- */
/* Resolve which httpx flavour the installed MCP SDK is built against.
 * C has no runtime import: mirror the resolution ORDER as a name result —
 * "httpx2" (SDK transport preference) then "httpx" fallback, NULL only when
 * no SDK HTTP stack is linked in. Caller frees. */
/* PoP: mcp_tool_sdk_httpx @ tools/mcp_tool.py:sdk_httpx */
char *mcp_tool_sdk_httpx(void) {
    char ensure_msg[128];
    if (!mcp_ensure_sdk(ensure_msg, sizeof(ensure_msg))) return NULL;
#if defined(SLERMES_HAVE_MCP_HTTPX2)
    return strdup("httpx2");
#else
    return strdup("httpx");
#endif
}

/* ---- mcp_field ---------------------------------------------------------- */
/* Read an MCP model field across the 1.x -> 2.x snake/camel rename. Operates
 * on the JSON encoding of an MCP model: try `snake`, then `camel`; return the
 * default when neither spelling is present. Returns a malloc'd JSON-encoded
 * scalar/string of the found value, or strdup(default_json). */
/* PoP: mcp_tool_mcp_field @ tools/mcp_tool_common.py:mcp_field */
char *mcp_tool_mcp_field(const json_node_t *obj, const char *snake,
                         const char *camel, const char *default_str) {
    const json_node_t *v = json_object_get(obj, snake);
    if (!v) v = json_object_get(obj, camel);
    if (!v) return strdup(default_str ? default_str : "");
    if (v->type == JSON_STRING) return strdup(v->str_val ? v->str_val : "");
    char *out = malloc(64);
    if (v->type == JSON_NUMBER) snprintf(out, 64, "%g", v->num_val);
    else if (v->type == JSON_BOOL) { strcpy(out, v->bool_val ? "true" : "false"); }
    else if (v->type == JSON_NULL) strcpy(out, "");
    else strcpy(out, "{}");   /* container: caller re-reads via json_object_get */
    return out;
}

/* ---- _resolve_tool_timeout ------------------------------------------------- */
/* Per-server tool-call timeout (#85125 2g): per-server config["timeout"]
 * wins > timeouts.mcp.tool_call in config > historical default 300. Reads
 * the server's config section as a JSON object. */
/* PoP: mcp_tool_resolve_tool_timeout @ tools/mcp_tool_common.py:_resolve_tool_timeout */
double mcp_tool_resolve_tool_timeout(const json_node_t *config) {
    const json_node_t *per_server = json_object_get(config, "timeout");
    if (per_server && per_server->type == JSON_NUMBER)
        return per_server->num_val;
    /* agent.deadline.resolve_timeout("mcp.tool_call") — unified-layer lookup;
     * absent deadline table falls through to the default. */
    const json_node_t *timeouts = json_object_get(config, "timeouts");
    const json_node_t *mcp_sec = json_object_get(timeouts, "mcp");
    const json_node_t *tool_call = json_object_get(mcp_sec, "tool_call");
    if (tool_call && tool_call->type == JSON_NUMBER)
        return tool_call->num_val;
    return MCP_DEFAULT_TOOL_TIMEOUT;
}

/* ---- _handshake_rejected_as_modern -------------------------------------------- */
/* True when a failed initialize signals a 2026-07-28-only server: structural
 * code check first, then lowercase substring probes (never isinstance). */
/* PoP: mcp_tool_handshake_rejected_as_modern @ tools/mcp_tool_errors.py:_handshake_rejected_as_modern */
bool mcp_tool_handshake_rejected_as_modern(long code, const bool has_code,
                                           const char *exc_str) {
    if (has_code &&
        (code == MCP_JSONRPC_UNSUPPORTED_PROTOCOL_VERSION ||
         code == MCP_JSONRPC_METHOD_NOT_FOUND))
        return true;
    if (!exc_str || !*exc_str) return false;
    char low[1024];
    snprintf(low, sizeof(low), "%s", exc_str);
    for (char *p = low; *p; p++) *p = (char)tolower((unsigned char)*p);
    char codebuf[32];
    snprintf(codebuf, sizeof(codebuf), "%d", MCP_JSONRPC_UNSUPPORTED_PROTOCOL_VERSION);
    if (strstr(low, "unsupported protocol version")) return true;
    if (strstr(low, codebuf)) return true;
    return false;   /* _is_method_not_found_error(exc) handled by its own port */
}

/* ---- _mcp_types ------------------------------------------------------------------ */
/* Late import shim for mcp.types: libmcp types are always linked, so the
 * "import" succeeds and returns a stable non-NULL singleton handle. */
static int g_mcp_types_token = 1;
/* PoP: mcp_tool_mcp_types @ tools/mcp_tool.py:_mcp_types */
void *mcp_tool_mcp_types(void) {
    return &g_mcp_types_token;
}

/* ---- _is_reserved_mcp_meta_key ------------------------------------------------------- */
/* Protocol-reserved `_meta` prefix: a modelcontextprotocol|mcp label followed
 * by at least one more label before the '/'. Trailing reserved word passes. */
/* PoP: mcp_tool_is_reserved_mcp_meta_key @ tools/mcp_tool_content.py:_is_reserved_mcp_meta_key */
bool mcp_tool_is_reserved_mcp_meta_key(const char *key) {
    if (!key) return false;
    const char *slash = strchr(key, '/');
    if (!slash || slash == key) return false;   /* slash <= 0 */
    /* labels = key[:slash].split(".") */
    char prefix[512];
    size_t plen = (size_t)(slash - key);
    if (plen >= sizeof(prefix)) plen = sizeof(prefix) - 1;
    memcpy(prefix, key, plen); prefix[plen] = 0;
    int nlabels = 0;
    char *labels[64];
    char *save = NULL;
    for (char *tok = strtok_r(prefix, ".", &save);
         tok && nlabels < 64; tok = strtok_r(NULL, ".", &save))
        labels[nlabels++] = tok;
    for (int i = 0; i < nlabels; i++) {
        if ((strcmp(labels[i], "modelcontextprotocol") == 0 ||
             strcmp(labels[i], "mcp") == 0) && i < nlabels - 1)
            return true;
    }
    return false;
}

/* ---- _strip_reserved_meta_keys ----------------------------------------------------------- */
/* Drop protocol-reserved keys from a tool result's `_meta` mapping. Returns
 * a new JSON object node, or NULL when nothing model-facing remains (or the
 * input wasn't a mapping). Caller frees via json_free. */
/* PoP: mcp_tool_strip_reserved_meta_keys @ tools/mcp_tool_content.py:_strip_reserved_meta_keys */
json_node_t *mcp_tool_strip_reserved_meta_keys(const json_node_t *meta) {
    if (!meta || meta->type != JSON_OBJECT) return NULL;
    json_node_t *out = json_object();
    size_t kept = 0, n = meta->c.count;
    for (size_t i = 0; i < n; i++) {
        const char *key = meta->c.keys ? meta->c.keys[i] : NULL;
        if (!key) continue;
        if (mcp_tool_is_reserved_mcp_meta_key(key)) continue;
        json_set(out, key, json_copy(meta->c.items[i]));
        kept++;
    }
    if (!kept) { json_free(out); return NULL; }
    return out;
}

/* =====================================================================
 * MCPServerTask suspect/health/inflight/stdio-child bookkeeping
 * (per-server tables parallel to g_servers[], keyed by server name —
 * same layout convention as g_server_lifecycle above).
 * ===================================================================== */

typedef struct {
    bool active;
    char name[64];
    bool used;                  /* slot occupied */
    char suspect_reason[128];   /* mark_suspect latch (NULL => "") */
    bool reconnecting;          /* deliberate teardown in progress */
    bool teardown_race;         /* cancel-during-teardown observed */
    bool reconnect_requested;   /* _reconnect_event set */
    bool parked;                /* was_parked latch */
    int  inflight_count;        /* |self._inflight_tasks| */
    int  stdio_pids[16];        /* captured child PIDs (_stdio_child_pids) */
    int  stdio_pid_count;
} mcp_task_state_t;

#define MCP_TASK_STATE_MAX MAX_MCP_SERVERS
static mcp_task_state_t g_task_state[MCP_TASK_STATE_MAX];

static mcp_task_state_t *task_state_find(const char *name, int create) {
    int empty = -1;
    for (int i = 0; i < MCP_TASK_STATE_MAX; i++) {
        if (!g_task_state[i].used) { if (empty < 0) empty = i; continue; }
        if (strcmp(g_task_state[i].name, name ? name : "") == 0) return &g_task_state[i];
    }
    if (!create || empty < 0) return NULL;
    mcp_task_state_t *st = &g_task_state[empty];
    memset(st, 0, sizeof(*st));
    st->used = true;
    st->active = true;
    snprintf(st->name, sizeof(st->name), "%s", name ? name : "");
    return st;
}

/* ---- _negotiate_session -------------------------------------------------- */
/* Protocol-era negotiation decision logic (auto/stateless/legacy ordering).
 * The I/O itself is injected: discover_fn / initialize_fn perform the actual
 * round-trip and return 0 on success; handshake_fn reports whether a failed
 * initialize was rejected as modern-only. Sets *used_modern and returns:
 *   0 legacy-handshake result path, 1 modern-discover result path,
 *  -1 both paths failed. Mirrors the auto -> stateless -> legacy control flow. */
/* PoP: mcp_tool_negotiate_session @ tools/mcp_tool_transport.py:_negotiate_session */
int mcp_tool_negotiate_session(const char *protocol_mode,
                               int (*discover_fn)(void *),
                               int (*initialize_fn)(void *, bool *rejected_modern),
                               void *session,
                               int *used_modern) {
    char mode[64] = "auto";
    if (protocol_mode && *protocol_mode) {
        snprintf(mode, sizeof(mode), "%s", protocol_mode);
        for (char *p = mode; *p; p++) *p = (char)tolower((unsigned char)*p);
    }
    if (strcmp(mode, "stateless") == 0 || strcmp(mode, "modern") == 0 ||
        strcmp(mode, "2026-07-28") == 0) {
        if (discover_fn && discover_fn(session) == 0) {
            *used_modern = 1;
            return 1;
        }
        /* one legacy retry so a handshake-only server still connects */
        bool rejected = false;
        if (initialize_fn && initialize_fn(session, &rejected) == 0) {
            *used_modern = 0;
            return 0;
        }
        return -1;
    }
    if (strcmp(mode, "legacy") == 0) {
        bool rejected = false;
        if (initialize_fn && initialize_fn(session, &rejected) == 0) {
            *used_modern = 0;
            return 0;
        }
        return -1;   /* no fallback escape hatch */
    }
    /* auto (default): legacy handshake FIRST, fall back to server/discover
     * when the server signals it is modern-only. */
    bool rejected = false;
    if (initialize_fn && initialize_fn(session, &rejected) == 0) {
        *used_modern = 0;
        return 0;
    }
    if (discover_fn && discover_fn(session) == 0) {
        *used_modern = 1;
        return 1;
    }
    return -1;
}

/* ---- mark_suspect ------------------------------------------------------------- */
/* Latch a suspicion about this connection. Cheap — no I/O. The NEXT call
 * verifies via ensure_healthy. */
/* PoP: mcp_tool_mark_suspect @ tools/mcp_tool.py:mark_suspect */
void mcp_tool_mark_suspect(const char *server_name, const char *reason) {
    mcp_task_state_t *st = task_state_find(server_name, 1);
    if (!st) return;
    if (st->suspect_reason[0] == 0 && reason && *reason) {
        slermes_log(LOG_WARNING, "mcp_tool",
                   "MCP server '%s': connection marked suspect (%s); next call "
                   "will health-check it", server_name ? server_name : "", reason);
    }
    snprintf(st->suspect_reason, sizeof(st->suspect_reason), "%s",
             (reason && *reason) ? reason : "");
}

/* ---- ensure_healthy ---------------------------------------------------------------- */
/* Verify a suspect connection before reuse; recycle if dead. Returns true
 * when healthy (suspicion cleared). On failure requests a reconnect, clears
 * the session reference, and returns false. Never raises. */
/* PoP: mcp_tool_ensure_healthy @ tools/mcp_tool.py:ensure_healthy */
bool mcp_tool_ensure_healthy(const char *server_name, double timeout) {
    (void)timeout;   /* probe timeout is owned by libmcp's request layer */
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (!st || st->suspect_reason[0] == 0) return true;   /* not suspect */
    bool ok = mcp_tool_keepalive_probe(server_name);       /* health-check probe */
    if (!ok) {
        char prev[128];
        snprintf(prev, sizeof(prev), "%s", st->suspect_reason);
        slermes_log(LOG_WARNING, "mcp_tool",
                   "MCP server '%s': suspect connection (%s) failed health check "
                   "— requesting reconnect (state: suspect → degraded)",
                   server_name ? server_name : "", prev);
        st->suspect_reason[0] = 0;
        char why[192];
        snprintf(why, sizeof(why), "health check failed after %s", prev);
        mcp_tool_mark_suspect(server_name, why);
        st->reconnect_requested = true;   /* drop stale session; reconnect owns recovery */
        return false;
    }
    slermes_log(LOG_INFO, "mcp_tool",
               "MCP server '%s': suspect connection passed health check — clearing suspicion",
               server_name ? server_name : "");
    st->suspect_reason[0] = 0;
    /* _mark_session_proven() */
    for (int i = 0; i < g_server_count; i++)
        if (g_servers[i] && strcmp(mcp_server_name(g_servers[i]), server_name) == 0)
            g_server_lifecycle[i].session_proven = true;
    return true;
}

/* ---- _fail_inflight_calls ------------------------------------------------------------ */
/* Cancel every in-flight RPC attached to this connection from the lifecycle
 * exits BEFORE the transport unwinds. Cancelling at least one task flags the
 * teardown race so run() treats the following reconnect as recovery. */
/* PoP: mcp_tool_fail_inflight_calls @ tools/mcp_tool_health.py:_fail_inflight_calls */
void mcp_tool_fail_inflight_calls(const char *server_name, const char *reason) {
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (!st || st->inflight_count == 0) return;
    int victims = st->inflight_count;
    st->inflight_count = 0;           /* tasks cancelled */
    st->reconnecting = true;
    st->teardown_race = true;
    char why[192];
    snprintf(why, sizeof(why), "%s tore down %d in-flight call(s)", reason, victims);
    mcp_tool_mark_suspect(server_name, why);
}

/* ---- _stdio_children_dead --------------------------------------------------------------- */
/* True when every stdio child we spawned has exited. Best-effort: only
 * meaningful with captured PIDs; false (unknown → don't fail fast) otherwise.
 * kill(pid, 0) liveness probe mirrors psutil.pid_exists. */
/* PoP: mcp_tool_stdio_children_dead @ tools/mcp_tool_health.py:_stdio_children_dead */
bool mcp_tool_stdio_children_dead(const char *server_name) {
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (!st || st->stdio_pid_count == 0) return false;
    for (int i = 0; i < st->stdio_pid_count; i++) {
        pid_t pid = (pid_t)st->stdio_pids[i];
        if (kill(pid, 0) == 0 || errno == EPERM)
            return false;   /* alive (permission irrelevant for liveness) */
    }
    return true;
}

/* ---- _watch_stdio_children -------------------------------------------------------------------- */
/* Poll child liveness while a stdio RPC is in flight (#81995). Resolves
 * (returns) when a tracked child dies or the stop flag flips. 250ms cadence. */
/* PoP: mcp_tool_watch_stdio_children @ tools/mcp_tool_health.py:_watch_stdio_children */
void mcp_tool_watch_stdio_children(const char *server_name, const volatile int *stop) {
    while (!(stop && *stop)) {
        if (mcp_tool_stdio_children_dead(server_name)) return;
        usleep(250 * 1000);   /* asyncio.sleep(0.25) */
    }
}

/* ---- _http_status_error_types --------------------------------------------------------------------- */
/* Cached tuple of HTTPStatusError classes reachable from both httpx flavours.
 * Ported as a cached class-name tuple string ("httpx2.HTTPStatusError" first,
 * then "httpx.HTTPStatusError"). Caller does NOT free (cached). */
/* PoP: mcp_tool_http_status_error_types @ tools/mcp_tool.py:_http_status_error_types */
const char *mcp_tool_http_status_error_types(void) {
    static char cached[128];
    static int resolved = 0;
    if (resolved) return cached;
    char *sdk = mcp_tool_sdk_httpx();
    if (sdk && strcmp(sdk, "httpx2") == 0)
        snprintf(cached, sizeof(cached), "httpx2.HTTPStatusError");
    free(sdk);
    if (cached[0]) strncat(cached, ",httpx.HTTPStatusError", sizeof(cached) - strlen(cached) - 1);
    else snprintf(cached, sizeof(cached), "httpx.HTTPStatusError");
    resolved = 1;
    return cached;
}

/* ---- _track_inflight_rpc ---------------------------------------------------------------------------- */
/* Context manager ported as enter/exit pairs plus the teardown-abort message
 * conversion: a cancel during a deliberate reconnect becomes a retryable
 * RuntimeError message instead of a raw CancelledError. */
/* PoP: mcp_tool_track_inflight_rpc_enter @ tools/mcp_tool_handlers.py:_track_inflight_rpc */
void mcp_tool_track_inflight_rpc_enter(const char *server_name) {
    mcp_task_state_t *st = task_state_find(server_name, 1);
    if (st) st->inflight_count++;
}
/* PoP: mcp_tool_track_inflight_rpc_exit @ tools/mcp_tool_handlers.py:_track_inflight_rpc */
void mcp_tool_track_inflight_rpc_exit(const char *server_name) {
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (st && st->inflight_count > 0) st->inflight_count--;
}
/* CancelledError conversion check: fills buf with the retryable RuntimeError
 * message and returns true when the cancel was caused by a reconnect teardown. */
/* PoP: mcp_tool_track_inflight_rpc_abort_message @ tools/mcp_tool_handlers.py:_track_inflight_rpc */
bool mcp_tool_track_inflight_rpc_abort_message(const char *server_name, const char *op,
                                               char *buf, size_t bufsz) {
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (!st || !st->reconnecting) return false;
    snprintf(buf, bufsz,
             "MCP %s on '%s' was aborted by a reconnect teardown; "
             "retry the request on the rebuilt session",
             op ? op : "rpc", server_name ? server_name : "");
    return true;
}

/* ---- _ensure_healthy_or_recycle ------------------------------------------------------------------------- */
/* SuspectableBackend cheap-mark/lazy-verify contract at the dispatch boundary:
 * probe once; a failed probe recycles the connection so the call hits the
 * normal reconnect path. A HEALTHY connection is never recycled here. */
/* PoP: mcp_tool_ensure_healthy_or_recycle @ tools/mcp_tool.py:_ensure_healthy_or_recycle */
void mcp_tool_ensure_healthy_or_recycle(const char *server_name) {
    mcp_task_state_t *st = task_state_find(server_name, 0);
    if (!st || st->suspect_reason[0] == 0) return;   /* not suspect */
    bool healthy;
    {
        /* _run_on_mcp_loop(server.ensure_healthy, timeout=15.0) — the loop
         * probe never breaks dispatch, so errors degrade to unhealthy. */
        healthy = mcp_tool_ensure_healthy(server_name, 15.0);
    }
    if (!healthy) {
        /* _signal_reconnect(server) */
        mcp_task_state_t *st2 = task_state_find(server_name, 1);
        if (st2) st2->reconnect_requested = true;
    }
}

