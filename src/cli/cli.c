/*
 * cli.c — CLI orchestrator for Slermes C.
 * Manages interactive CLI session: prompt, input, agent loop.
 */


/* PoP: CLI loop (port of cli.py, slermes_cli/secret_prompt.py, slermes_cli/auth_commands.py) */
#include "slermes_core_types.h"
#include "slermes_home.h"
#include "file_ops.h"
#include "slermes_agent.h"
#include "slermes_display.h"
#include "slermes_skin.h"
#include "slermes_json.h"
#include "slermes_xai_retirement.h"
#include "slermes_logger.h"
#include "slermes_markdown.h"
#include "slermes_gateway.h"
#include "slermes_cli.h"
#include "approval.h"
#include "slermes_cdp.h"
#include "slermes_audit.h"
#include "slermes_onboarding.h"
#include "provider.h"
#include "ansi.h"
#include "plugin.h"
#include "line_edit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <fcntl.h>
#include "slermes_tirith.h"
#include "registry.h"
#include "banner_boot.h"
#include "port_utils_ports.h"

/* ================================================================
 *  State
 * ================================================================ */

typedef struct {
    agent_state_t agent;
    slermes_config_t config;
    bool interactive;
    bool running;
    bool json_output;        /* H14: --json flag for JSON output mode */
    char session_arg[64];  /* --session id */
    display_kawaii_t spinner;  /* KawaiiSpinner for LLM wait animation */
} cli_state_t;

/* Line editor instance (NULL in non-interactive mode) */
static line_edit_t *g_le = NULL;

/* Tab completion callback for line editor */
static char **cli_complete(const char *partial, void *user_data) {
    (void)user_data;
    int count = 0;
    int cap = 64;
    char **matches = malloc(sizeof(char*) * cap);
    if (!matches) return NULL;
    const command_def_t *cmd = commands_get_all();
    size_t plen = strlen(partial);
    for (int i = 0; cmd && cmd[i].name; i++) {
        const char *name = cmd[i].name;
        if (*name == '/') name++;
        if (strncmp(name, partial, plen) == 0) {
            if (count + 2 >= cap) {
                cap *= 2;
                char **tmp = realloc(matches, sizeof(char*) * cap);
                if (!tmp) { for (int j = 0; j < count; j++) free(matches[j]); free(matches); return NULL; }
                matches = tmp;
            }
            matches[count++] = strdup(cmd[i].name);
        }
        if (cmd[i].alias && strncmp(cmd[i].alias + 1, partial, plen) == 0) {
            if (count + 2 >= cap) {
                cap *= 2;
                char **tmp = realloc(matches, sizeof(char*) * cap);
                if (!tmp) { for (int j = 0; j < count; j++) free(matches[j]); free(matches); return NULL; }
                matches = tmp;
            }
            matches[count++] = strdup(cmd[i].alias);
        }
    }
    matches[count] = NULL;
    return matches;
}

static cli_state_t g_cli;

/* Type-ahead buffer — captures keystrokes during LLM call */
#define TYPE_AHEAD_BUF_SIZE 8192
static char g_type_ahead_buf[TYPE_AHEAD_BUF_SIZE];
static size_t g_type_ahead_len;
static pthread_t g_type_ahead_thread;
static volatile bool g_type_ahead_running;

/* Type-ahead reader thread: captures stdin keystrokes during LLM call.
   Runs in non-blocking mode so it can be stopped cleanly. */
static void *type_ahead_reader(void *arg) {
    (void)arg;
    if (isatty(STDIN_FILENO) != 1) return NULL;
    /* Set stdin to non-blocking */
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    while (g_type_ahead_running) {
        char c;
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n > 0) {
            /* Store captured char */
            if (g_type_ahead_len < TYPE_AHEAD_BUF_SIZE - 1) {
                g_type_ahead_buf[g_type_ahead_len++] = c;
                g_type_ahead_buf[g_type_ahead_len] = '\0';
            }
        }
        /* 50ms poll interval — fast enough to not miss keystrokes */
        usleep(50000);
    }
    /* Restore original blocking mode */
    fcntl(STDIN_FILENO, F_SETFL, flags);
    return NULL;
}

/* ================================================================
 *  Skin integration
 * ================================================================ */

static skin_t *g_skin = NULL;

/* SIGWINCH flag — set when terminal resized */
static volatile sig_atomic_t g_winch_flag = 0;

static void cli_sigwinch_handler(int sig) {
    (void)sig;
    g_winch_flag = 1;
}

/* Map a skin color name (e.g. "cyan", "red:bold") to display_color_t.
 * Returns fallback on unknown name. */
static display_color_t cli_skin_to_color(const char *name, display_color_t fallback) {
    if (!name) return fallback;
    if (strcmp(name, "black") == 0)   return DISPLAY_BLACK;
    if (strcmp(name, "red") == 0)     return DISPLAY_RED;
    if (strcmp(name, "green") == 0)   return DISPLAY_GREEN;
    if (strcmp(name, "yellow") == 0)  return DISPLAY_YELLOW;
    if (strcmp(name, "blue") == 0)    return DISPLAY_BLUE;
    if (strcmp(name, "magenta") == 0) return DISPLAY_MAGENTA;
    if (strcmp(name, "cyan") == 0)    return DISPLAY_CYAN;
    if (strcmp(name, "white") == 0)   return DISPLAY_WHITE;
    return fallback;
}

/* Get a skin color by dotted key, with hardcoded fallback. */
static display_color_t cli_skin_color(const char *key, display_color_t fallback) {
    if (!g_skin) return fallback;
    const char *name = skin_get(g_skin, key, NULL);
    return cli_skin_to_color(name, fallback);
}

/* Initialize skin from config. Falls back to skin_default() on error.
 * Auto-selects light/dark preset based on terminal theme when no skin configured. */
static void cli_skin_init(void) {
    const char *path = g_cli.config.skin_path;
    if (path && path[0]) {
        g_skin = load_skin(path);
        if (!g_skin) {
            fprintf(stderr, "Warning: failed to load skin '%s': %s\n",
                    path, skin_error());
        }
    }
    if (!g_skin) {
        /* Auto-detect light/dark theme when no explicit skin configured */
        if (!display_is_dark_theme()) {
            g_skin = skin_load_preset("daylight");
            if (!g_skin)
                g_skin = skin_default();
        } else {
            g_skin = skin_default();
        }
    }
}

/* ================================================================
 *  Tool event callback — wired to agent_loop for visual feedback
 * ================================================================ */

/* Tool event callback attached to agent_state_t.
 * Called by agent_loop for tool.started, tool.completed, tool.failed.
 * Returns non-zero to continue event propagation. */
static int cli_tool_event_cb(const char *event_type, const char *tool_name,
                              const char *args_or_result, void *userdata) {
    (void)userdata;
    if (!tool_name) return 1;

    if (strcmp(event_type, "tool.started") == 0) {
        /* Build preview from JSON args */
        char *preview = display_tool_preview(tool_name, args_or_result);
        display_tool_activity(tool_name, preview, DISPLAY_CYAN);
        free(preview);
    } else if (strcmp(event_type, "tool.completed") == 0) {
        /* Quick result summary */
        display_printf(DISPLAY_GREEN, DISPLAY_DIM, "  ┊ ✓ %s", tool_name);
        /* Check if result has a compact success indicator or diff */
        if (args_or_result) {
            json_t *res = json_parse(args_or_result, NULL);
            if (res && res->type == JSON_OBJECT) {
                /* V11: Show inline diff for patch tool */
                if (strcmp(tool_name, "patch") == 0) {
                    const char *diff_text = json_get_str(res, "diff", NULL);
                    if (diff_text) {
                        printf("\n");
                        char *formatted = display_inline_diff(diff_text);
                        if (formatted) {
                            printf("%s", formatted);
                            free(formatted);
                        }
                    }
                }
                const char *summary = json_get_str(res, "success", NULL);
                if (!summary) summary = json_get_str(res, "output", NULL);
                if (summary && strcmp(tool_name, "patch") != 0) {
                    char truncated[96];
                    size_t slen = strlen(summary);
                    if (slen > 77) {
                        memcpy(truncated, summary, 77);
                        memcpy(truncated + 77, "...", 4); /* includes null */
                    } else {
                        memcpy(truncated, summary, slen + 1);
                    }
                    printf(" %s", truncated);
                }
            }
            json_free(res);
        }
        printf("\n");
        fflush(stdout);
    } else if (strcmp(event_type, "tool.failed") == 0) {
        display_printf(DISPLAY_RED, DISPLAY_DIM, "  ┊ ✗ %s", tool_name);
        if (args_or_result) {
            json_t *res = json_parse(args_or_result, NULL);
            if (res && res->type == JSON_OBJECT) {
                const char *err = json_get_str(res, "error", NULL);
                if (err) {
                    char truncated[80];
                    snprintf(truncated, sizeof(truncated), " %.77s", err);
                    printf("%s", truncated);
                }
            }
            json_free(res);
        }
        printf("\n");
        fflush(stdout);
    }

    return 1; /* continue propagation */
}

/* ================================================================
 *  Display helpers
 * ================================================================ */

/* Boot banner — LIVE Slermes parity (PoP: cli.py::show_banner +
 * slermes_cli/banner.py::build_welcome_banner). Rendering lives in
 * src/slermes_cli/banner_boot.c; this call site supplies the live agent
 * state (model, cwd, session id, YOLO flag) and the active skin. */
static void print_banner(void) {
    if (!g_cli.interactive) return;

    const char *yolo_env = getenv("SLERMES_YOLO_MODE");
    if (!yolo_env || !*yolo_env) yolo_env = getenv("SLERMES_YOLO_MODE");

    banner_boot_info_t bi;
    memset(&bi, 0, sizeof(bi));
    bi.model         = g_cli.config.model[0] ? g_cli.config.model : "";
    bi.cwd           = getcwd(NULL, 0);
    bi.session_id    = g_cli.agent.session_id;
    bi.context_length = SLERMES_MAX_CTX_TOKENS;
    bi.yolo          = (yolo_env && *yolo_env) ? true : false;
    bi.compact       = false;
    bi.skin          = g_skin;

    banner_boot_show(&bi);
    free((void *)bi.cwd);

    /* Auto-load goal from mind-palace */
    if (g_cli.interactive) {
        char gp[4096];
        const char *home = getenv("SLERMES_HOME") ? getenv("SLERMES_HOME") :
                           getenv("HOME") ? getenv("HOME") : ".";
        snprintf(gp, sizeof(gp), "%s/mind-palace/goal-mantra.md", home);
        FILE *gf = fopen(gp, "r");
        if (gf) {
            char line[256], first[256] = "";
            while (fgets(line, sizeof(line), gf)) {
                if (line[0] == '#' || line[0] == '\n') continue;
                memcpy(first, line, sizeof(first) - 1);
                first[sizeof(first) - 1] = '\0';
                break;
            }
            fclose(gf);
            if (first[0]) {
                char *nl = strchr(first, '\n');
                if (nl) *nl = '\0';
                display_printf(cli_skin_color("colors.dim", DISPLAY_WHITE), DISPLAY_DIM,
                               "  Goal: %s\n", first);
            }
        }
    }
    printf("\n");
}

/* Streaming output callback — prints tokens directly to stdout */
static int cli_stream_cb(const char *token, void *userdata) {
    (void)userdata;
    /* Check for interrupt — abort streaming if user interrupted */
    if (g_cli.agent.interrupted)
        return 1;
    /* Stop spinner on first token (if interactive) */
    if (g_cli.interactive && g_cli.spinner.active)
        display_kawaii_stop(&g_cli.spinner, NULL);
    printf("%s", token);
    fflush(stdout);
    return 0;
}

/* ================================================================
 *  CLI main
 * ================================================================ */

/* ──────────────────────────────────────────────
 *  H14: JSON output helpers for --json mode
 * ────────────────────────────────────────────── */

/* Escape a string for JSON output (backslash, quote, newline, tab).
 * Caller must free() the result. Returns NULL on allocation failure. */
/* json_escape_string provided by libjson (slermes_json.h) — shared across ports. */

/* Print a JSON-formatted response to stdout.
 * Fields: response, session_id, status (ok/error) */
/* H14: --json flag for JSON output mode */
static bool g_json_cmd_active = false;
static FILE *g_json_cmd_fp = NULL;
static int g_json_cmd_saved_stdout = -1;

/* Start capturing stdout for JSON wrapping */
static void json_capture_start(void) {
    if (!g_json_cmd_active) return;
    fflush(stdout);
    g_json_cmd_saved_stdout = dup(STDOUT_FILENO);
    g_json_cmd_fp = tmpfile();
    if (g_json_cmd_fp)
        dup2(fileno(g_json_cmd_fp), STDOUT_FILENO);
}

/* Stop capture, restore stdout, return captured text (must free) */
static char *json_capture_stop(void) {
    if (!g_json_cmd_active || g_json_cmd_saved_stdout < 0) return NULL;
    fflush(stdout);
    dup2(g_json_cmd_saved_stdout, STDOUT_FILENO);
    close(g_json_cmd_saved_stdout);
    g_json_cmd_saved_stdout = -1;

    if (!g_json_cmd_fp) return NULL;
    rewind(g_json_cmd_fp);
    long sz = 0;
    char *buf = NULL;
    if (fseek(g_json_cmd_fp, 0, SEEK_END) == 0) {
        sz = ftell(g_json_cmd_fp);
        rewind(g_json_cmd_fp);
        if (sz > 0) {
            buf = (char *)calloc(1, sz + 1);
            if (buf) fread(buf, 1, sz, g_json_cmd_fp);
        }
    }
    fclose(g_json_cmd_fp);
    g_json_cmd_fp = NULL;
    return buf;
}

static void cli_json_respond(const char *response, const char *session_id, const char *status) {
    char *esc_resp = response ? json_escape_string(response) : strdup("\"null\"");
    printf("{\"response\":%s,\"session_id\":\"%s\",\"status\":\"%s\"}\n",
           esc_resp ? esc_resp : "null",
           session_id && session_id[0] ? session_id : "",
           status ? status : "ok");
    free(esc_resp);
}

/* Port of Python slermes_cli/main.py:main().
 * AG26: Port of Python slermes_cli/main.py:main().
 * AG26: Port of Python slermes_cli/main.py:cli_main().
 * AG26: Port of Python slermes_cli/xai_retirement.py:main().
 * AG26: Port of Python slermes_cli/providers.py:main().
 * AG26: Port of Python slermes_cli/webhook.py:main().
 * AG26: Port of Python slermes_cli/main.py:_main().
 */
/* Shared top-level usage printer (argparse --help parity). Both this file's
 * -h/--help handler and main.c's top-level handler call it, so the text has
 * exactly one home. */
void cli_print_usage(void) {
    printf("Usage: slermes [options] [message...]\n");
    printf("Options:\n");
    printf("  --help, -h         Show this help message\n");
    printf("  --version, -v      Show version information\n");
    printf("  --session <id>     Attach to a specific session\n");
    printf("  --json             JSON output mode (for scripting)\n");
    printf("  --profile <name>   Use named config profile\n");
    printf("  gateway            Start the multi-platform gateway\n");
    printf("  cron               Run the cron scheduler\n");
    printf("  status             Show session status\n");
    printf("  dump               Dump system debug info\n");
    printf("  logs               View agent log files\n");
    printf("  tools              List registered tools\n");
    printf("  plugins            List installed plugins\n");
    printf("  secrets            Manage secrets\n");
    printf("  skills             Manage installed skills\n");
        printf("  commands [page]    List slash commands (paged; page 1 by default)\n");
        printf("  --tui              Start the terminal UI (requires ncurses)\n");
    printf("\nSlash commands (interactive mode): /help for full list\n");
}

int cli_main(int argc, char **argv) {
    display_init();
    setup_logging();
    slermes_log(LOG_INFO, "cli", "CLI initialized");
    memset(&g_cli, 0, sizeof(g_cli));
    g_cli.interactive = (isatty(STDIN_FILENO) == 1);
    g_cli.running = true;

    /* Load config */
    slermes_config_load(&g_cli.config, NULL);
    slermes_config_load_env(&g_cli.config);
    commands_set_quick_config(&g_cli.config);
    /* P19: Enable SIGHUP-based config reload */
    slermes_config_setup_reload();

    /* D13: Install SIGWINCH handler for terminal resize */
    {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = cli_sigwinch_handler;
        sigaction(SIGWINCH, &sa, NULL);
    }

    /* L04: Check for retired xAI models and warn */
    {
        xai_retirement_result_t ret = slermes_xai_find_retired(&g_cli.config);
        for (int i = 0; i < ret.count; i++) {
            char *msg = slermes_xai_format_issue(&ret.issues[i]);
            if (msg) {
                fprintf(stderr, "\033[33mWarning:\033[0m %s\n", msg);
                free(msg);
            }
        }
    }

    /* O13: Initialize TIRITH policy engine with defaults + custom config */
    tirith_policy_global_init(&g_cli.config.security);

    /* Wire TIRITH scan settings from config */
    if (g_cli.config.security.tirith_path[0])
        tirith_set_path(g_cli.config.security.tirith_path);
    tirith_set_enabled(g_cli.config.security.tirith_enabled);

    /* Init audit logging */
    char log_dir[512];
    slermes_log_dir(log_dir, sizeof(log_dir));
    audit_init(log_dir);

    /* Initialize skin (loads from config.skin_path, falls back to default) */
    cli_skin_init();
    display_set_skin(g_skin);

    /* Initialize agent */
    init_agent(&g_cli.agent);
    /* Wire tool event callback for activity feed — after init_agent (memset) */
    g_cli.agent.tool_event_cb = cli_tool_event_cb;
    g_cli.agent.tool_event_data = &g_cli;
    /* Set streaming callback for interactive mode */
    if (g_cli.interactive) {
        g_cli.agent.stream_cb = cli_stream_cb;
        g_cli.agent.stream_data = &g_cli;
    }
    /* Initialize tools */
    tools_init_all();

    /* Discover and load plugins from ~/.slermes/plugins/ */
    char plugin_dir[4096] = "";
    const char *slermes_home = getenv("SLERMES_HOME");
    if (!slermes_home) slermes_home = getenv("HOME");
    if (slermes_home)
        snprintf(plugin_dir, sizeof(plugin_dir), "%s/.slermes/plugins", slermes_home);
    if (plugin_dir[0]) {
        plugin_registry_t *plugins = plugin_registry_new();
        if (plugins) {
            int n = plugin_registry_discover(plugins, plugin_dir);
            if (n > 0) {
                plugin_registry_init_all(plugins);
                /* Store on agent for lifecycle management */
                g_cli.agent.plugin_reg = plugins;
            } else {
                plugin_registry_free(plugins);
            }
        }
    }

    /* Copy tools registry to agent */
    g_cli.agent.tools = *get_registry();
    /* Copy config fields to agent — agent_configure_from_config sets ALL
     * llm config fields (max_retries, temperature, top_p, fallback, etc.)
     * that were NEVER being wired before. This was the #1 linkage bug. */
    agent_configure_from_config(&g_cli.agent, &g_cli.config);
    memcpy(g_cli.agent.slermes_home, g_cli.config.config_path,
           sizeof(g_cli.agent.slermes_home));

    /* Apply config values to runtime state */
    if (g_cli.config.personality[0])
        context_set_system(&g_cli.agent, g_cli.config.personality);
    commands_set_verbose(g_cli.config.verbose);
    approval_set_yolo(g_cli.config.yolo_mode);
    commands_set_fast(g_cli.config.fast_mode);

    /* Apply compression config */
    g_cli.agent.compress_enabled = g_cli.config.compress_enabled;

    /* V11: Set spinner type from config */
    g_cli.spinner.type = display_parse_spinner_type(g_cli.config.display.spinner_style);

    /* Apply CDP URL for browser CDP tools */
    if (g_cli.config.cdp_url[0])
        cdp_set_url(g_cli.config.cdp_url);

    /* Trim /config.yaml suffix */
    char *slash = strrchr(g_cli.agent.slermes_home, '/');
    if (slash) *slash = '\0';

    /* O15: File permission hardening — secure sensitive files */
    {
        const char *home = g_cli.agent.slermes_home[0] ? g_cli.agent.slermes_home : NULL;
        if (!home) home = getenv("SLERMES_HOME");
        if (!home) home = getenv("HOME");
        if (home)
            slermes_file_permissions_harden(home, NULL, NULL, geteuid());
    }

    /* O12: Audit log rotation — 10MB max, 5 rotated files, 30-day expiry */
    audit_set_rotation(10240, 5, 30);

    /* Set up persistent allowlist path and load saved approvals */
    {
        const char *home = g_cli.agent.slermes_home[0] ? g_cli.agent.slermes_home : NULL;
        if (!home) home = getenv("SLERMES_HOME");
        if (!home) home = getenv("HOME");
        if (home) {
            char allowlist_path[SLERMES_PATH_MAX];
            snprintf(allowlist_path, sizeof(allowlist_path), "%s/allowlist.json", home);
            approval_set_allowlist_path(allowlist_path);
            approval_load_allowlist();
        }
    }

    /* Check for -h/--help early for fast exit */
    bool arg_has_help = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            arg_has_help = true;
            break;
        }
    }

    /* Parse --json flag (order-independent) */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--json") == 0) {
            g_cli.json_output = true;
            for (int j = i; j < argc - 1; j++)
                argv[j] = argv[j + 1];
            argc--;
            i--;
        }
    }

    /* Parse --profile flag (order-independent, consumes value) */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--profile") == 0) {
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                slermes_set_profile(argv[i + 1]);
                /* Remove profile and its value from argv */
                for (int j = i; j < argc - 2; j++)
                    argv[j] = argv[j + 2];
                argc -= 2;
                i--; /* Re-check this position */
            } else {
                fprintf(stderr, "Error: --profile requires a profile name\n");
                fprintf(stderr, "Usage: slermes --profile <name> [message...]\n");
                agent_free(&g_cli.agent);
                return 1;
            }
        }
    }

    /* Check for help flag */
        if (arg_has_help || (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0))) {
            cli_print_usage();
            agent_free(&g_cli.agent);
            return 0;
        }

        /* Fail fast on a clean install instead of firing a stub HTTP request. */
        {
            struct stat st;
            bool cfg_exists = (stat(g_cli.config.config_path, &st) == 0);
            bool stub = g_cli.config.model[0]
                             && strcmp(g_cli.config.model, "stub-model") == 0
                             && strcmp(g_cli.config.base_url, "http://127.0.0.1:8899/v1") == 0;
                    bool local_cmd = false;
                    if (argc > 1 && argv[1][0] != '-') {
                        char slash[512];
                        snprintf(slash, sizeof(slash), "/%s", argv[1]);
                        local_cmd = (commands_resolve(slash) != NULL);
                    }
                    if ((!cfg_exists || stub) && !local_cmd) {
                printf("No provider configured");
                printf(stub ? " (config points at the local stub)" : " (no config file)");
                printf(".\n");
                printf("Run: slermes setup\n");
                                printf("Or set your provider API key in ~/.slermes/.env and re-run.\n");
                agent_free(&g_cli.agent);
                return 2;
            }
        }

        /* Check for one-shot mode */
if (argc > 1) {
        const char *session_id = NULL;
        int arg_start = 1;
        if (argc > 2 && strcmp(argv[1], "--session") == 0) {
            session_id = argv[2];
            snprintf(g_cli.session_arg, sizeof(g_cli.session_arg), "%s", session_id);
            arg_start = 3;
        } else if (argc == 2 && strcmp(argv[1], "--session") == 0) {
            fprintf(stderr, "Error: --session requires a session ID\n");
            fprintf(stderr, "Usage: slermes --session <session_id> [message...]\n");
            agent_free(&g_cli.agent);
            return 1;
        }

        /* Check for -e/--eval batch mode */
        if (arg_start < argc && (strcmp(argv[arg_start], "-e") == 0 || strcmp(argv[arg_start], "--eval") == 0)) {
            arg_start++; /* skip -e flag */
        }

        /* Check for known subcommands (dispatch as slash commands) */
        /* I02a: Allow both "insights" and "/insights" forms */
        if (arg_start < argc && argv[arg_start][0] != '-') {
            const char *cmd = argv[arg_start];
            /* I02d: Empty argument — exit cleanly */
            if (!cmd || !cmd[0]) {
                agent_free(&g_cli.agent);
                return 0;
            }
            if (cmd[0] == '/') {
                cmd++;  /* Strip leading slash for lookup */
                /* I02b: Strip multiple leading slashes (///help → help) */
                while (*cmd == '/') cmd++;
            }
            /* I02c: Strip trailing whitespace from command */
            char cmd_stripped[256];
            size_t cmd_slen = strlen(cmd);
            size_t cmd_end = cmd_slen;
            while (cmd_end > 0 && (cmd[cmd_end-1] == ' ' || cmd[cmd_end-1] == '\t' || cmd[cmd_end-1] == '\r' || cmd[cmd_end-1] == '\n'))
                cmd_end--;
            if (cmd_end < cmd_slen) {
                memcpy(cmd_stripped, cmd, cmd_end);
                cmd_stripped[cmd_end] = '\0';
                cmd = cmd_stripped;
            }
            /* Special case: version prints banner */
            if (strcmp(cmd, "version") == 0) {
                printf("WuBu Slermes v%s\n", SLERMES_VERSION);
                printf("C Translation — Phase 5 target\n");
                printf("Build: %s %s\n", __DATE__, __TIME__);
                agent_free(&g_cli.agent);
                return 0;
            }
            /* F04: "chat" subcommand enters interactive mode instead of sending "chat" to LLM */
            if (strcmp(cmd, "chat") == 0) {
                /* Don't send "chat" as a prompt — fall through to interactive mode below.
                 * Skip the one-shot message processing, go directly to interactive loop. */
                goto start_interactive;
            }
            /* Any command in the full COMMANDS[] table (plus its aliases)
             * dispatches as a slash command — no hardcoded subset. This is
             * the name-parity surface: every Python COMMAND_REGISTRY entry
             * with a C handler works as `slermes /<cmd>`. */
            char slash_cmd[512];
            snprintf(slash_cmd, sizeof(slash_cmd), "/%s", cmd);
            if (commands_resolve(slash_cmd)) {
                /* Build full slash command string */
                char cmd_input[8192];
                snprintf(cmd_input, sizeof(cmd_input), "/%s", cmd);
                /* Append remaining args */
                for (int j = arg_start + 1; j < argc; j++) {
                    size_t clen = strlen(cmd_input);
                    snprintf(cmd_input + clen, sizeof(cmd_input) - clen, " %s", argv[j]);
                }
                commands_dispatch(cmd_input, &g_cli.agent);
                /* Also try skill command if dispatch failed */
                if (!commands_try_skill(cmd_input, &g_cli.agent)) {
                    /* CL13: Try user-defined quick command */
                    commands_try_quick(cmd_input, &g_cli.agent);
                }
                agent_close_db(&g_cli.agent);
                agent_free(&g_cli.agent);
                return 0;
            }

            /* Slermes commands that have no C handler yet. Without this guard
             * they fall through as a one-word chat prompt and wait on the
             * provider socket (or hang forever with the stub config). Fail
             * closed with a clear message instead of pretending they ran. */
            if (arg_start + 1 == argc) {
                static const char *unported[] = {
                    "context", "plan", "diff", "approvals", "review", "rewind",
                    "palette", "worktree", "autoprune", "discard", "refine",
                    "wake", "loop", "mute", "login", NULL
                };
                for (int u = 0; unported[u]; u++) {
                    if (strcmp(cmd, unported[u]) == 0) {
                        fprintf(stderr,
                            "Command '%s' is not ported in this build. "
                            "Try /help for the commands that are available.\n", cmd);
                        agent_close_db(&g_cli.agent);
                        agent_free(&g_cli.agent);
                        return 2;
                    }
                }
            }
        }

        /* I02: Reject unknown flags instead of sending to LLM */
        static const char *known_flags[] = {
            "--help", "-h", "--json", "--session", "--eval", "-e",
            "--version", "-v", "--profile", NULL
        };
        for (int i = arg_start; i < argc; i++) {
            if (argv[i][0] == '-') {
                bool known = false;
                for (int k = 0; known_flags[k]; k++) {
                    if (strcmp(argv[i], known_flags[k]) == 0) {
                        known = true;
                        break;
                    }
                }
                if (!known) {
                    fprintf(stderr, "Error: unknown flag '%s'\n", argv[i]);
                    fprintf(stderr, "Run 'slermes --help' for usage.\n");
                    agent_free(&g_cli.agent);
                    return 1;
                }
            }
        }

        if (arg_start < argc) {
            /* L04: Reject unknown /commands immediately instead of sending to LLM */
            if (argv[arg_start][0] == '/') {
                fprintf(stderr, "Unknown command: %s. Try /help\n", argv[arg_start]);
                agent_free(&g_cli.agent);
                return 1;
            }

            /* Open DB and load session if specified */
            if (g_cli.agent.slermes_home[0]) {
                agent_open_db(&g_cli.agent);
                if (session_id) agent_load_session(&g_cli.agent, session_id);
            }

            /* Concatenate args as message */
            size_t total = 0;
            for (int i = arg_start; i < argc; i++)
                total += strlen(argv[i]) + 1;
            char *msg = (char *)malloc(total + 1);
            msg[0] = '\0';
            for (int i = arg_start; i < argc; i++) {
                if (i > arg_start) strcat(msg, " ");
                strcat(msg, argv[i]);
            }

            /* The one-shot path reaches agent_chat without ever having applied
             * the config to the agent: agent_configure_from_config() is called
             * at startup for the interactive path, but tracing showed it never
             * runs here, so state->llm.provider/model stayed empty and the
             * first request went to an empty URL. The turn then reported
             * "Stream drop: / after 0.0s" -- exit 0, status ok, no model ever
             * contacted. Apply it here; it is idempotent. */
            agent_configure_from_config(&g_cli.agent, &g_cli.config);

            /* Show spinner during LLM call */
            if (g_cli.interactive)
                display_kawaii_start(&g_cli.spinner, "thinking", true);
            char *resp = agent_chat(&g_cli.agent, msg);
            if (g_cli.interactive)
                display_kawaii_stop(&g_cli.spinner, NULL);
            if (g_cli.json_output) {
                cli_json_respond(resp, g_cli.agent.session_id, resp ? "ok" : "error");
            } else {
                /* V10: Render markdown in responses */
                char *rendered = resp ? slermes_markdown_render(resp, 0) : NULL;
                const char *display_text = rendered ? rendered : (resp ? resp : "(no response)");
                const char *border = g_skin ? skin_get(g_skin, "colors.response_border", NULL) : NULL;
                if (border && border[0] == '#')
                    display_panel_hex("Response", display_text, border);
                else
                    display_panel("Response", display_text, DISPLAY_CYAN);
                free(rendered);
            }
            free(resp);
            free(msg);

            agent_close_db(&g_cli.agent);
            agent_free(&g_cli.agent);
            return 0;
        }

        /* --session without prompt: fall through to interactive with session loaded */
    }

    /* H09: Pipe input mode — non-interactive, no args, read from stdin line by line */
    if (!g_cli.interactive && argc <= 1) {
        char line[65536];
        bool db_open = false;

        while (fgets(line, sizeof(line), stdin)) {
            /* Trim trailing newline */
            size_t len = strlen(line);
            while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r'))
                line[--len] = '\0';
            if (len == 0) continue;

            /* Open DB on first input (lazy) */
            if (!db_open) {
                db_open = true;
                if (g_cli.agent.slermes_home[0])
                    agent_open_db(&g_cli.agent);
            }

            if (line[0] == '/') {
                /* Handle /exit and /quit specially */
                if (strcmp(line, "/exit") == 0 || strcmp(line, "/quit") == 0) {
                    if (g_cli.json_output)
                        cli_json_respond("Goodbye!", g_cli.agent.session_id, "ok");
                    break;
                }
                /* H14: In JSON mode, capture command output and wrap as JSON */
                if (g_cli.json_output) {
                    g_json_cmd_active = true;
                    json_capture_start();
                }
                bool handled = commands_dispatch(line, &g_cli.agent);
                if (g_cli.json_output) {
                    char *captured = json_capture_stop();
                    g_json_cmd_active = false;
                    if (handled) {
                        cli_json_respond(captured ? captured : "(ok)",
                                         g_cli.agent.session_id, "ok");
                    } else {
                        /* Try skill dispatch */
                        if (!commands_try_skill(line, &g_cli.agent)) {
                            /* CL13: Try quick command before reporting unknown */
                            if (!commands_try_quick(line, &g_cli.agent)) {
                                char err[512];
                                snprintf(err, sizeof(err), "Unknown command: %s", line);
                                cli_json_respond(err, g_cli.agent.session_id, "error");
                            }
                        } else {
                            cli_json_respond("(skill invoked)", g_cli.agent.session_id, "ok");
                        }
                    }
                    free(captured);
                } else {
                    if (!handled) {
                        if (!commands_try_skill(line, &g_cli.agent)) {
                            /* CL13: Try quick command before reporting unknown */
                            if (!commands_try_quick(line, &g_cli.agent)) {
                                printf("Unknown command: %s\n", line);
                            }
                        }
                    }
                }
            } else {
                /* Show spinner during LLM call (pipe mode) */
                if (g_cli.interactive && g_cli.running)
                    display_kawaii_start(&g_cli.spinner, "thinking", true);
                char *resp = agent_chat(&g_cli.agent, line);
                if (g_cli.interactive && g_cli.running)
                    display_kawaii_stop(&g_cli.spinner, NULL);
                if (g_cli.json_output) {
                    cli_json_respond(resp, g_cli.agent.session_id, resp ? "ok" : "error");
                } else {
                    /* V10: Render markdown in responses */
                    char *rendered = resp ? slermes_markdown_render(resp, 0) : NULL;
                    const char *display_text = rendered ? rendered : (resp ? resp : "(no response)");
                    const char *border = g_skin ? skin_get(g_skin, "colors.response_border", NULL) : NULL;
                    if (border && border[0] == '#')
                        display_panel_hex("Response", display_text, border);
                    else
                        display_panel("Response", display_text, DISPLAY_CYAN);
                    free(rendered);
                }
                free(resp);
            }
        }

        /* If json_output and no input was processed, emit a status */
        if (g_cli.json_output && !db_open) {
            char buf[256];
            snprintf(buf, sizeof(buf),
                     "{\"response\":\"No input provided. Use pipe or args.\","
                     "\"session_id\":\"%s\",\"status\":\"idle\"}",
                     g_cli.agent.session_id[0] ? g_cli.agent.session_id : "");
            printf("%s\n", buf);
        }

        if (db_open) {
            agent_close_db(&g_cli.agent);
        }
        agent_free(&g_cli.agent);
        return 0;
    }

start_interactive:
    /* Interactive mode */
    print_banner();

    /* First-run onboarding: show welcome message + tips once per install */
    {
        char *opath = onboarding_default_path();
        if (opath) {
            static const char *ONBOARDING_CLI_FIRST_RUN = "cli_first_run";
            if (!is_seen(opath, ONBOARDING_CLI_FIRST_RUN)) {
                printf("\n");
                display_panel_hex(" Welcome to Slermes C ", "",
                    "#CD7F32");
                printf("\n");
                display_print_info("Slermes — a fully C11 agent, built from scratch.");
                display_print_info("One static binary - no Python, no npm, no Docker.");
                display_print_info("");
                display_print_info("Quick start:");
                display_print_info("  /help       - List all slash commands");
                display_print_info("  /tools      - See what I can do");
                display_print_info("  /doctor     - System diagnostics");
                display_print_info("  /setup      - Configure providers and models");
                display_print_info("  /key        - Manage API keys");
                display_print_info("");
                display_print_info("Type a message to start a conversation, or");
                display_print_info("type /help <command> for details on a specific command.");

                /* S1: Check if config needs setup — provider/model/key missing */
                if (!g_cli.config.provider_cfg.provider[0] ||
                    !g_cli.config.provider_cfg.api_key[0] ||
                    !g_cli.config.provider_cfg.model[0]) {
                    printf("\n");
                    display_panel_hex(" Setup Needed ", "",
                        "#FF6B35");
                    display_print_info("No provider or API key is configured yet.");
                    display_print_info("To get started quickly, run:  /setup");
                    display_print_info("This will guide you through choosing a provider,");
                    display_print_info("entering your API key, and selecting a model.");
                    display_print_info("You can also run /key alone to manage API keys.");
                    display_print_info("Need help? Check /help setup or /help doctor.");
                }

                printf("\n");
                mark_seen(opath, ONBOARDING_CLI_FIRST_RUN);
            }
            free(opath);
        }
    }

    /* Open DB and optionally load session */
    if (g_cli.agent.slermes_home[0]) {
        agent_open_db(&g_cli.agent);
        if (g_cli.session_arg[0])
            agent_load_session(&g_cli.agent, g_cli.session_arg);
    }

    char input[65536];
    /* Initialize line editor for interactive mode */
    if (g_cli.interactive) {
        g_le = line_edit_create(cli_complete, NULL);
        if (g_le) {
            char hist_path[1024];
            snprintf(hist_path, sizeof(hist_path), "%s/.slermes_history",
                     g_cli.agent.slermes_home[0] ? g_cli.agent.slermes_home : getenv("HOME") ? getenv("HOME") : ".");
            line_edit_load_history(g_le, hist_path);
        }
    }


        /* Show initial status bar */
        if (g_cli.config.display.statusbar) {
            display_statusbar(
                g_cli.agent.llm.model,
                g_cli.agent.session_id,
                0,
                0,
                g_cli.agent.max_iterations,
                0,
                0.0);
        }
while (g_cli.running) {
        /* P19: Check SIGHUP-based config reload before each input */
        slermes_config_check_reload(&g_cli.config, NULL);

        /* D13: Check SIGWINCH flag — re-draw prompt on terminal resize */
        if (g_winch_flag) {
            g_winch_flag = 0;
            if (g_cli.interactive && g_le) {
                printf("\r\033[K");
                fflush(stdout);
            }
        }

        /* Get prompt symbol from skin branding or fallback */
    const char *prompt_symbol = NULL;
    if (g_skin) prompt_symbol = skin_get_branding(g_skin, "prompt_symbol", NULL);
    if (!prompt_symbol) prompt_symbol = "slermes>";

    if (g_cli.interactive && g_le) {
        /* Use line editor with tab completion and history */
        char prompt[64];
        snprintf(prompt, sizeof(prompt), "\n%s ", prompt_symbol);

        /* Multi-line support: read initial line, then continue if backslash-ending */

        /* D16: Inject type-ahead buffer captured during LLM call */
        if (g_type_ahead_len > 0 && g_le) {
            line_edit_set_text(g_le, g_type_ahead_buf);
            g_type_ahead_len = 0;
            g_type_ahead_buf[0] = '\0';
        }

        char *line = line_edit_read(g_le, prompt);
        if (!line) break;  /* EOF/Ctrl-D/Ctrl-C */
        strncpy(input, line, sizeof(input) - 1);
        input[sizeof(input) - 1] = '\0';
        free(line);

        /* Backslash-continuation: if line ends with \, strip it and read next line */
        size_t input_len = strlen(input);
        while (input_len > 0 && input[input_len - 1] == '\\') {
            input[input_len - 1] = '\0';  /* Remove trailing backslash */
            input_len--;                   /* Update length */

            /* Read continuation line with continuation prompt */
            char prompt2[64];
            snprintf(prompt2, sizeof(prompt2), "\n%s ", ">");
            char *cont = line_edit_read(g_le, prompt2);
            if (!cont) break;  /* EOF cancels continuation */

            size_t cont_len = strlen(cont);
            size_t remaining = sizeof(input) - input_len - 1;
            if (remaining > cont_len)
                remaining = cont_len;
            if (remaining > 0) {
                /* Add space to separate lines, then append continuation */
                input[input_len] = ' ';
                memcpy(input + input_len + 1, cont, remaining);
                input[input_len + 1 + remaining] = '\0';
                input_len = strlen(input);
            }
            free(cont);
        }
    } else {
            if (g_cli.interactive)
                display_printf(cli_skin_color("colors.prompt", DISPLAY_GREEN), DISPLAY_BOLD,
                               "\n%s ", prompt_symbol);
            fflush(stdout);
            if (!fgets(input, sizeof(input), stdin)) break;

        /* Backslash-continuation in fallback mode */
        size_t input_len = strlen(input);
        while (input_len > 0 && input[input_len - 1] == '\\') {
            input[input_len - 1] = '\0';
            char cont[8192];
            if (!fgets(cont, sizeof(cont), stdin)) break;
            size_t cont_len = strlen(cont);
            /* Strip trailing newline from continuation */
            while (cont_len > 0 && (cont[cont_len-1] == '\n' || cont[cont_len-1] == '\r'))
                cont[--cont_len] = '\0';
            size_t remaining = sizeof(input) - strlen(input) - 1;
            if (remaining > cont_len) remaining = cont_len;
            if (remaining > 0) {
                size_t in_len = strlen(input);
                memcpy(input + in_len, " ", 1);
                in_len += 1;
                memcpy(input + in_len, cont, remaining);
                input[in_len + remaining] = '\0';
            }
            input_len = strlen(input);
        }
    }

        /* Strip trailing newline */
        size_t len = strlen(input);
        while (len > 0 && (input[len-1] == '\n' || input[len-1] == '\r'))
            input[--len] = '\0';

        if (len == 0) continue;

        /* Check for slash commands — dispatch via registry */
        if (input[0] == '/') {
            if (commands_dispatch(input, &g_cli.agent))
                continue;
            /* Try skill command before reporting unknown */
            if (commands_try_skill(input, &g_cli.agent))
                continue;
            /* CL13: Try user-defined quick commands from config */
            if (commands_try_quick(input, &g_cli.agent))
                continue;
            /* Unknown command */
            if (g_cli.json_output) {
                char err[512]; snprintf(err, sizeof(err), "Unknown command: %s. Try /help", input);
                cli_json_respond(err, g_cli.agent.session_id, "error");
            } else {
                printf("Unknown command: %s. Try /help\n", input);
            }
            continue;
        }

        /* Run agent — show spinner until first token arrives */
        if (g_cli.interactive)
            display_kawaii_start(&g_cli.spinner, "thinking", true);

        /* Start type-ahead reader to capture keystrokes during LLM call */
        if (g_cli.interactive && isatty(STDIN_FILENO) == 1) {
            g_type_ahead_len = 0;
            g_type_ahead_running = true;
            g_type_ahead_buf[0] = '\0';
            pthread_create(&g_type_ahead_thread, NULL, type_ahead_reader, NULL);
        }

        char *resp = agent_chat(&g_cli.agent, input);

        /* Stop type-ahead reader and collect buffered input */
        if (g_cli.interactive && isatty(STDIN_FILENO) == 1) {
            g_type_ahead_running = false;
            pthread_join(g_type_ahead_thread, NULL);
        }
        if (resp) {
            /* In streaming mode, content was already printed by callback.
             * Only print final newline and handle errors. */
            if (g_cli.interactive && g_cli.agent.stream_cb) {
                printf("\n");
                if (g_cli.json_output) {
                    cli_json_respond(resp, g_cli.agent.session_id,
                                     strncmp(resp, "Error:", 6) == 0 ? "error" : "ok");
                } else if (strncmp(resp, "Error:", 6) == 0) {
                    printf("%s\n", resp);
                }
            } else {
                if (g_cli.json_output) {
                    cli_json_respond(resp, g_cli.agent.session_id, "ok");
                } else {
                    /* V10: Render markdown in responses */
                    char *rendered = resp ? slermes_markdown_render(resp, 0) : NULL;
                    const char *display_text = rendered ? rendered : (resp ? resp : "(no response)");
                    const char *border = g_skin ? skin_get(g_skin, "colors.response_border", NULL) : NULL;
                    if (border && border[0] == '#')
                        display_panel_hex("Response", display_text, border);
                    else
                        display_panel("Response", display_text, DISPLAY_CYAN);
                    free(rendered);
                }
            }
            free(resp);
        } else {
            if (g_cli.json_output) {
                cli_json_respond("No response", g_cli.agent.session_id, "error");
            } else {
                printf("Error: No response\n");
            }
        }

        /* Show status bar after each response (if enabled) */
        if (g_cli.interactive && g_cli.config.display.statusbar) {
            display_statusbar(
                g_cli.agent.llm.model,
                g_cli.agent.session_id,
                g_cli.agent.user_turn_count,
                g_cli.agent.session_total_tokens,
                g_cli.agent.max_iterations,
                g_cli.agent.iteration_count,
                g_cli.agent.session_estimated_cost_usd);
        }
    }

    agent_close_db(&g_cli.agent);
    /* Save history for next session */
    if (g_cli.interactive && g_le) {
        char hist_path[1024];
        snprintf(hist_path, sizeof(hist_path), "%s/.slermes_history",
                 g_cli.agent.slermes_home[0] ? g_cli.agent.slermes_home : getenv("HOME") ? getenv("HOME") : ".");
        line_edit_save_history(g_le, hist_path);
    }
    agent_free(&g_cli.agent);
    return 0;
}

/* === merged from port_voice.c === */
/**
 * port_voice.c — Port of Python: cli.py (voice helpers)
 *
 * Real C implementations for voice/continuous listening functions.
 */

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Port of Python: is_continuous_active */
bool is_continuous_active(void *ctx)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "is_continuous_active: null context");
        return false;
    }
    const char *mode = getenv("SLERMES_VOICE_MODE");
    bool continuous = (mode && strcmp(mode, "continuous") == 0);
    slermes_log(LOG_DEBUG, "port", "is_continuous_active: mode=%s continuous=%d",
               mode ? mode : "(null)", continuous);
    return continuous;
}

/* Port of Python: _continuous_on_silence */
/* PoP: continuous_on_silence @ agent/thread_scoped_output.py:silence */
void continuous_on_silence(void *ctx)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "continuous_on_silence: null context");
        return;
    }
    const char *threshold = getenv("SLERMES_SILENCE_THRESHOLD");
    int ms = threshold ? atoi(threshold) : 2000;
    slermes_log(LOG_INFO, "port", "continuous_on_silence: threshold=%dms", ms);
}


/* === merged from parity_gaps.c (worktree merge verdict cache) === */
#define WORKTREE_MERGE_CACHE_MAX 1000
#include <limits.h>



/* ── Worktree merge verdict cache ────────────────────────────────────────
 */
/* PoP: worktree_merge_cache_path @ slermes_cli/worktree_ops.py:_worktree_merge_cache_path */
char *cli_worktree_merge_cache_path(void) {
    const char *home = slermes_home();
    if (!home) return NULL;
    char *cache_dir = malloc(strlen(home) + 7); /* "/cache" + '\0' */
    if (!cache_dir) return NULL;
    sprintf(cache_dir, "%s/cache", home);
    char *path = malloc(strlen(cache_dir) + 31);
    if (!path) { free(cache_dir); return NULL; }
    sprintf(path, "%s/worktree_merge_verdicts.json", cache_dir);
    free(cache_dir);
    return path;
}

/* PoP: cli_load_worktree_merge_cache @ slermes_cli/worktree_ops.py:_load_worktree_merge_cache */
json_t *cli_load_worktree_merge_cache(void) {
    char *path = cli_worktree_merge_cache_path();
    if (!path) return json_object();
    size_t len = 0;
    char *content = file_read_text(path, &len);
    free(path);
    if (!content) return json_object();
    json_t *raw = json_parse(content, NULL);
    free(content);
    if (!raw || raw->type != JSON_OBJECT) {
        if (raw) json_free(raw);
        return json_object();
    }
    json_t *entries = json_obj_get(raw, "verdicts");
    if (!entries || entries->type != JSON_OBJECT) {
        json_t *out = json_object();
        json_free(raw);
        return out;
    }
    /* Filter to bool verdicts only. */
    json_t *out = json_object();
    for (size_t i = 0; i < entries->c.count; i++) {
        json_t *v = entries->c.items[i];
        if (v && v->type == JSON_BOOL) {
            json_set(out, entries->c.keys[i], json_bool(v->bool_val));
        }
    }
    json_free(raw);
    return out;
}

/* PoP: cli_save_worktree_merge_cache @ slermes_cli/worktree_ops.py:_save_worktree_merge_cache */
void cli_save_worktree_merge_cache(json_t *verdicts) {
    if (!verdicts) return;
    char *path = cli_worktree_merge_cache_path();
    if (!path) return;

    json_t *out = json_object();
    json_set(out, "version", json_number(1));
    json_t *verdicts_out = json_object();

    /* Collect keys (preserve insertion order). */
    const char **keys = NULL;
    size_t nkeys = 0, cap = 0;
    for (size_t i = 0; i < verdicts->c.count; i++) {
        if (nkeys >= cap) {
            cap = cap ? cap * 2 : 16;
            keys = realloc(keys, cap * sizeof(char*));
            if (!keys) break;
        }
        json_t *v = verdicts->c.items[i];
        if (v && v->type == JSON_BOOL)
            keys[nkeys++] = verdicts->c.keys[i];
    }
    /* Only keep last WORKTREE_MERGE_CACHE_MAX entries. */
    size_t start = nkeys > WORKTREE_MERGE_CACHE_MAX ? nkeys - WORKTREE_MERGE_CACHE_MAX : 0;
    for (size_t i = start; i < nkeys; i++) {
        json_t *v = json_obj_get(verdicts, keys[i]);
        if (v && v->type == JSON_BOOL)
            json_set(verdicts_out, keys[i], json_bool(v->bool_val));
    }
    free(keys);
    json_set(out, "verdicts", verdicts_out);

    char *payload = json_serialize(out);
    json_free(out);
    if (!payload) { free(path); return; }

    /* Write atomically via temp + rename. */
    char tmp_path[PATH_MAX];
    snprintf(tmp_path, sizeof(tmp_path), "%s.%d.tmp", path, (int)getpid());
    FILE *f = fopen(tmp_path, "w");
    if (f) {
        fputs(payload, f);
        fclose(f);
        util_rename_replace(tmp_path, path);
    } else {
        /* Best-effort cleanup of temp file on failure. */
        unlink(tmp_path);
    }
    free(payload);
    free(path);
}
