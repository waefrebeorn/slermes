/*
 * main.c — WuBu Slermes C entry point.
 *
 * Phase 5 target: full slermes binary equivalent.
 * Current: dispatches to CLI or gateway based on argv.
 */


/* PoP: C entry point (port of cli.py) */

#include "slermes_core_types.h"
#include "slermes_cli.h"
#include "slermes_gateway.h"
#include "slermes_agent.h"
#include "registry.h"
#include "app_state.h"
#include "cli.h"
#include "slermes_onboarding.h"
#include "plugin.h"
#include "acp/server.h"
#include "slermes_mcp_serve.h"
#include "slermes_secrets.h"
#include "slermes_api_server.h"
#include "dotenv.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <ctype.h>

/* MinGW native: Winsock is not auto-initialized (MSYS2 does it for us,
 * but the pre-built libhttp/http.o was built against MSYS2's POSIX layer
 * and calls getaddrinfo/socket/connect without ever calling WSAStartup.
 * On a plain MinGW binary that returns WSANOTINITIALISED, so every HTTP
 * request fails with "The system cannot find the path specified" and the
 * stub server receives zero requests. Call it once at startup. */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
static void winsock_init(void) {
    WSADATA wsa;
    WORD ver = MAKEWORD(2, 2);
    if (WSAStartup(ver, &wsa) != 0) {
        fprintf(stderr, "[main] WSAStartup failed: %d\n", WSAGetLastError());
    }
}
#else
static void winsock_init(void) {}
#endif

/* Forward declaration for startup initialization */
extern void mcp_init_all(void);
extern void tools_init_all(void);

/* L03: Crash-resistant stdio — ignore SIGPIPE so broken pipe
 * (OSError in Python terms) doesn't crash the agent. */
static void install_safe_stdio(void) {
    signal(SIGPIPE, SIG_IGN);
}

/* Credential env var suffixes that need ASCII sanitization */
static const char *CRED_SUFFIXES[] = {"_API_KEY", "_TOKEN", "_SECRET", "_KEY", NULL};

/* Port of Python slermes_cli/env_loader.py: load ~/.slermes/.env via libdotenv
 * and sanitize credential values. Must be called before any config/API init. */
/* PoP: load_env @ tools/skills_tool.py:load_env */
static bool load_env(void) {
    /* Determine SLERMES_HOME */
    const char *home_env = getenv("SLERMES_HOME");
        if (!home_env || !home_env[0]) home_env = getenv("SLERMES_HOME");
        char slermes_home[512];
        if (home_env && home_env[0]) {
            snprintf(slermes_home, sizeof(slermes_home), "%s", home_env);
        } else {
                const char *user_home = getenv("HOME");
                if (!user_home) return false;
                /* Try ~/.slermes first, then ~/.slermes */
                snprintf(slermes_home, sizeof(slermes_home), "%s/.slermes", user_home);
                if (access(slermes_home, F_OK) != 0) {
                    snprintf(slermes_home, sizeof(slermes_home), "%s/.slermes", user_home);
                    if (access(slermes_home, F_OK) != 0)
                        return false; /* No Slermes home found */
                }
            }

    /* Build .env path */
    char env_path[1024];
    snprintf(env_path, sizeof(env_path), "%s/.env", slermes_home);

    if (access(env_path, F_OK) != 0)
        return false; /* No .env file */

    /* Load via libdotenv */
    env_t *env = dotenv_load(env_path, NULL);
    if (!env) return false;

    /* Export to process environment */
    dotenv_export(env);

    /* Sanitize credential values: strip non-ASCII chars */
    size_t idx = 0;
    const char *key, *value;
    while (dotenv_iter(env, &idx, &key, &value)) {
        if (!key || !value) continue;
        /* Check if key ends with a credential suffix */
        bool is_cred = false;
        for (int si = 0; CRED_SUFFIXES[si]; si++) {
            size_t slen = strlen(CRED_SUFFIXES[si]);
            size_t klen = strlen(key);
            if (klen >= slen && strcmp(key + klen - slen, CRED_SUFFIXES[si]) == 0) {
                is_cred = true;
                break;
            }
        }
        if (!is_cred) continue;

        /* Check for non-ASCII characters */
        bool has_non_ascii = false;
        for (const char *p = value; *p; p++) {
            if ((unsigned char)*p > 127) { has_non_ascii = true; break; }
        }
        if (!has_non_ascii) continue;

        /* Strip non-ASCII and re-set the env var */
        size_t vlen = strlen(value);
        char *cleaned = malloc(vlen + 1);
        if (!cleaned) continue;
        size_t j = 0;
        for (const char *p = value; *p; p++) {
            if ((unsigned char)*p <= 127)
                cleaned[j++] = *p;
        }
        cleaned[j] = '\0';
        setenv(key, cleaned, 1);
        if (j < vlen)
            fprintf(stderr, "  Warning: %s contained %zu non-ASCII character(s) — stripped\n", key, vlen - j);
        free(cleaned);
    }

    dotenv_free(env);
    return true;
}

static void print_banner(void) {
    printf("WuBu Slermes v%s\n", SLERMES_VERSION);
    printf("Slermes C Translation\n");
    printf("Build: %s %s\n", __DATE__, __TIME__);
}

/* PoP: main @ cli.py:main */
int main(int argc, char **argv) {

    /* P78: MinGW native binary needs explicit Winsock init — MSYS2 does it
     * automatically, but the pre-built libhttp/http.o was built against MSYS2
     * and never calls WSAStartup itself. Without this getaddrinfo/socket/connect
     * all fail with WSANOTINITIALISED and the user sees "Stream drop: ... after
     * 0.0s" with zero tokens and an empty stub request log. */
    winsock_init();

    /* L03: Install crash-resistant stdio before any output */
    install_safe_stdio();

    /* C06: Load .env file into process environment (port of Python env_loader.py) */
    load_env();

    /* Every ported tool module registers itself through one of the 90
     * registry_init_<module>() entry points; nothing ran them, so the registry was nearly empty. */
    extern void slermes_tools_register_all(void);
    slermes_tools_register_all();

    if (argc > 1 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0)) {
        print_banner();
        return 0;
    }

    /* argparse --help parity: -h/--help prints usage and exits 0, before
     * any subcommand dispatch or first-run welcome banner (the Python
     * argparse handler fires wherever --help appears). */
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        cli_print_usage();
        return 0;
    }

    /* argparse unknown-flag parity: a leading-dash argument that is not a
     * recognized top-level option is an error (exit 2), never a fallthrough
     * into the welcome banner / interactive mode. Python's argparse exits 2
     * with "unrecognized arguments" for the same input. */
    if (argc > 1 && argv[1][0] == '-' && argv[1][1] != '\0') {
        static const char *KNOWN_FLAGS[] = {
            "--help", "-h", "--version", "-v", "--json", "--session",
            "--profile", "--eval", "-e", "--tui", NULL
        };
        bool recognized = false;
        for (int i = 0; KNOWN_FLAGS[i]; i++) {
            if (strcmp(argv[1], KNOWN_FLAGS[i]) == 0) {
                recognized = true;
                break;
            }
        }
        if (!recognized) {
            fprintf(stderr, "usage: slermes [options] [message...]\n");
            fprintf(stderr,
                    "slermes: error: unrecognized argument: %s\n"
                    "Try 'slermes --help' for the full option list.\n",
                    argv[1]);
            return 2;
        }
    }

    if (argc > 1 && strcmp(argv[1], "gateway") == 0) {
        return slermes_gateway_main(argc - 1, argv + 1);
    }

    if (argc > 1 && strcmp(argv[1], "logs") == 0) {
        /* Port of slermes_cli/main.py:2506 cmd_logs: `logs list` lists the files, anything else
         * tails one of them with the same filters the Python CLI accepts. */
        extern void cli_logs_list(void);
        extern void cli_logs_tail(const char *log_name, int num_lines, int follow,
                                  const char *level, const char *session,
                                  const char *since, const char *component);

        const char *log_name = "agent";
        int num_lines = 50;
        int follow = 0;
        const char *level = NULL, *session = NULL, *since = NULL, *component = NULL;

        for (int i = 2; i < argc; i++) {
            const char *a = argv[i];
            if (!strcmp(a, "list")) { cli_logs_list(); return 0; }
            if ((!strcmp(a, "-n") || !strcmp(a, "--lines")) && i + 1 < argc) { num_lines = atoi(argv[++i]); continue; }
            if (!strcmp(a, "-f") || !strcmp(a, "--follow")) { follow = 1; continue; }
            if (!strcmp(a, "--level") && i + 1 < argc) { level = argv[++i]; continue; }
            if (!strcmp(a, "--session") && i + 1 < argc) { session = argv[++i]; continue; }
            if (!strcmp(a, "--since") && i + 1 < argc) { since = argv[++i]; continue; }
            if (!strcmp(a, "--component") && i + 1 < argc) { component = argv[++i]; continue; }
            if (a[0] != '-') { log_name = a; continue; }
            fprintf(stderr, "logs: unrecognized option %s\n", a);
            return 2;
        }
        cli_logs_tail(log_name, num_lines, follow, level, session, since, component);
        return 0;
    }

    if (argc > 1 && strcmp(argv[1], "cron") == 0) {
        /* Forward declare — defined in scheduler.c */
        extern int slermes_cron_main(int, char**);
        return slermes_cron_main(argc - 1, argv + 1);
    }

    if (argc > 1 && strcmp(argv[1], "init") == 0) {
        extern bool slermes_config_init(const char *);
        slermes_config_init(NULL);
        return 0;
    }

    if (argc > 1 && strcmp(argv[1], "setup") == 0) {
            bool non_interactive = false;
                    bool help = false;
                    bool old_prime = false;
                    bool quick = false;
                    bool portal = false;
                    for (int i = 2; i < argc; i++) {
                        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
                            help = true;
                        else if (strcmp(argv[i], "--quick") == 0 || strcmp(argv[i], "-q") == 0)
                            quick = true;
                        else if (strcmp(argv[i], "--portal") == 0 || strcmp(argv[i], "-p") == 0)
                            portal = true;
                        else if (strcmp(argv[i], "--non-interactive") == 0 ||
                                 strcmp(argv[i], "-n") == 0) non_interactive = true;
                        else if (strcmp(argv[i], "--primeintellect") == 0 ||
                                 strcmp(argv[i], "--prime") == 0) old_prime = true;
                    }
                    if (help) {
                        printf("Usage: slermes setup [--quick] [--non-interactive] [--reset] [--portal] [section]\n");
                        printf("Sections: model, tts, terminal, gateway, tools, agent\n");
                        return 0;
                    }
                    if (old_prime) {
                        printf("'slermes setup --primeintellect' was removed.\n");
                        printf("Run 'slermes setup' to choose a provider or a custom endpoint.\n");
                        return 2;
                    }
                    extern bool slermes_config_setup_noninteractive(const char *);
                    extern bool slermes_config_setup_quick(const char *);
                    extern bool slermes_config_setup_portal(void);
                    if (quick) { slermes_config_setup_quick(NULL); return 0; }
                    if (portal) { slermes_config_setup_portal(); return 0; }
                    if (non_interactive) { slermes_config_setup_noninteractive(NULL); return 0; }
                    slermes_config_setup_interactive(NULL);
                    return 0;
        }

            if (argc > 1 && strcmp(argv[1], "doctor") == 0) {
                printf("=== Slermes Doctor ===\n\n");
        printf("-- Binary --\n  Version: %s\n\n", SLERMES_VERSION);
        printf("-- Config --\n");
        slermes_config_t cfg;
        if (slermes_config_load(&cfg, NULL)) {
            printf("  Config OK\n  Model: %s\n  Provider: %s\n",
                   cfg.model[0] ? cfg.model : "(not set)",
                   cfg.provider[0] ? cfg.provider : "(not set)");
        } else {
            printf("  Config: NOT FOUND (run: slermes init)\n");
        }
        printf("-- API Keys --\n");
        const char *keys[] = {"OPENAI_API_KEY", "ANTHROPIC_API_KEY", NULL};
        int nk = 0;
        for (int i = 0; keys[i]; i++) if (getenv(keys[i])) nk++;
        printf("  %d key(s) found\n", nk);
        if (!nk) printf("  Edit ~/.slermes/.env to add keys\n");
        printf("\n-- Summary --\n  slermes ready\n");
        return 0;
    }

    if (argc > 1 && strcmp(argv[1], "update") == 0) {
        /* Top-level updater (mirrors `slermes update`). The dashboard's
         * update button spawns `slermes update --yes` detached; --check is
         * the dry-run "any new commits?" path. cmd_update lives in
         * cli_cmd_system.c and is also registered as the /update slash
         * command. */
        extern void cmd_update(const char *args, void *state);
        const char *rest = (argc > 2) ? argv[2] : "";
        cmd_update(rest, NULL);
        return 0;
    }

    if (argc > 1 && strcmp(argv[1], "completions") == 0) {
        /* Print shell completion script */
        if (argc > 2) {
            if (strcmp(argv[2], "bash") == 0) {
                printf("# slermes bash completion — source: . <(slermes completions bash)\n");
                printf("_slermes_completions() {\n");
                printf("    local cur=\"${COMP_WORDS[COMP_CWORD]}\"\n");
                printf("    local opts=\"--help -h --version -v --session gateway cron api-server api_server --tui completions status dump logs tools plugins secrets skills model config history sessions usage insights copy\"\n");
                printf("    if [[ $COMP_CWORD -eq 1 ]]; then\n");
                printf("        COMPREPLY=($(compgen -W \"$opts\" -- \"$cur\"))\n");
                printf("    fi\n");
                printf("}\n");
                printf("complete -F _slermes_completions slermes\n");
                return 0;
            }
            if (strcmp(argv[2], "zsh") == 0) {
                printf("#compdef slermes\n");
                printf("_slermes() {\n");
                printf("    local -a opts\n");
                printf("    opts=(\n");
                printf("        '--help[Show help]' '-h[Show help]'\n");
                printf("        '--version[Show version]' '-v[Show version]'\n");
                printf("        '--session[Attach to session]:session:'\n");
                printf("        'gateway:Start gateway:->gateway'\n");
                printf("        'cron:Run scheduler:->cron'\n");
                printf("        'status:Show session status'\n");
                printf("        'dump:Dump system debug info'\n");
                printf("        'logs:View agent log files'\n");
                printf("        'tools:List registered tools'\n");
                printf("        'plugins:List installed plugins'\n");
                printf("        'secrets:Manage secrets'\n");
                printf("        'skills:Manage installed skills'\n");
                printf("        'model:Show current model'\n");
                printf("        'config:Show configuration'\n");
                printf("        'sessions:List sessions'\n");
                printf("        'usage:Show token usage'\n");
                printf("        '--tui[Start TUI]'\n");
                printf("        'completions:Generate completions:->completions'\n");
                printf("    )\n");
                printf("    _arguments $opts\n");
                printf("}\n");
                printf("_slermes \"$@\"\n");
                return 0;
            }
            if (strcmp(argv[2], "install") == 0) {
                const char *shell = getenv("SHELL");
                if (!shell) shell = "/bin/bash";
                if (strstr(shell, "zsh"))
                    printf("Add to ~/.zshrc:\n  source <(slermes completions zsh)\n");
                else
                    printf("Add to ~/.bashrc:\n  source <(slermes completions bash)\n");
                return 0;
            }
        }
        printf("Usage: slermes completions {bash|zsh|install}\n");
        return 0;
    }

    if (argc > 1 && strcmp(argv[1], "acp") == 0) {
        /* ACP server mode — JSON-RPC over stdio */
        acp_server_t *srv = acp_server_new();
        if (srv) {
            acp_server_run(srv);
            acp_server_free(srv);
        }
        return 0;
    }

    if (argc > 1 && (strcmp(argv[1], "mcp-serve") == 0 || strcmp(argv[1], "mcp_serve") == 0)) {
        /* MCP serve mode — expose Slermes tools as MCP HTTP server */
        int port = 9100;
        if (argc > 2) {
            char *end = NULL;
            long p = strtol(argv[2], &end, 10);
            if (end && *end == '\0' && p > 0 && p < 65536)
                port = (int)p;
        }

        slermes_config_t cfg;
        memset(&cfg, 0, sizeof(cfg));
        slermes_config_load(&cfg, NULL);
        slermes_config_load_env(&cfg);
        slermes_secrets_init(&cfg);

        tools_init_all();
        mcp_init_all();
        mcp_serve_set_port(port);

        fprintf(stderr, "[mcp-serve] Starting MCP HTTP server on port %d...\n", port);
        if (!mcp_serve_start()) {
            fprintf(stderr, "[mcp-serve] Failed to start server\n");
            return 1;
        }

        fprintf(stderr, "[mcp-serve] Server running. Press Ctrl+C to stop.\n");
        fprintf(stderr, "[mcp-serve] Endpoint: POST http://localhost:%d/mcp\n", port);

        /* Wait until interrupted */
        while (mcp_serve_is_running()) {
            sleep(1);
        }

        mcp_serve_stop();
        fprintf(stderr, "[mcp-serve] Server stopped.\n");
        return 0;
    }

    if (argc > 1 && (strcmp(argv[1], "api-server") == 0 || strcmp(argv[1], "api_server") == 0)) {
        /* API server mode — OpenAI-compatible REST API server */
        int port = 9101;
        if (argc > 2) {
            char *end = NULL;
            long p = strtol(argv[2], &end, 10);
            if (end && *end == '\0' && p > 0 && p < 65536)
                port = (int)p;
        }

        slermes_config_t cfg;
        memset(&cfg, 0, sizeof(cfg));
        slermes_config_load(&cfg, NULL);
        slermes_config_load_env(&cfg);
        slermes_secrets_init(&cfg);

        agent_state_t agent_state;
        init_agent(&agent_state);
        tools_init_all();
        agent_state.tools = *get_registry();

        /* Open session database for CRUD endpoints */
        char db_path[1024];
        snprintf(db_path, sizeof(db_path), "%s/.slermes/sessions",
                 getenv("SLERMES_HOME") ? getenv("SLERMES_HOME") : getenv("HOME"));
        agent_state.db = db_open(db_path, 0);

        /* Copy config into agent state */
        memcpy(agent_state.llm.base_url, cfg.base_url, sizeof(agent_state.llm.base_url));
        memcpy(agent_state.llm.api_key, cfg.api_key, sizeof(agent_state.llm.api_key));
        memcpy(agent_state.llm.model, cfg.model, sizeof(agent_state.llm.model));
        memcpy(agent_state.llm.provider, cfg.provider, sizeof(agent_state.llm.provider));
        agent_state.llm.max_tokens = cfg.provider_cfg.max_tokens;
        agent_state.llm.temperature = cfg.provider_cfg.temperature;

        fprintf(stderr, "[api-server] Starting API server on port %d...\n", port);
        if (!api_server_start(port, &cfg, &agent_state)) {
            fprintf(stderr, "[api-server] Failed to start server\n");
            agent_free(&agent_state);
            return 1;
        }

        fprintf(stderr, "[api-server] Server running. Press Ctrl+C to stop.\n");
        fprintf(stderr, "[api-server] Endpoints: GET /v1/models, POST /v1/chat/completions, GET /v1/tools, GET /v1/capabilities, GET /v1/agent/status, GET /health, GET /health/detailed\n");

        /* Wait until interrupted */
        while (api_server_is_running()) {
            sleep(1);
        }

        api_server_stop();
        if (agent_state.db) db_close(agent_state.db);
        agent_free(&agent_state);
        fprintf(stderr, "[api-server] Server stopped.\n");
        return 0;
    }

#ifdef HAS_NCURSES_TUI
    if (argc > 1 && (strcmp(argv[1], "--tui") == 0 || strcmp(argv[1], "tui") == 0)) {
        slermes_config_t cfg;
        memset(&cfg, 0, sizeof(cfg));
        slermes_config_load(&cfg, NULL);
        slermes_config_load_env(&cfg);

        /* L01: Initialize Bitwarden Secrets Manager */
        slermes_secrets_init(&cfg);

        agent_state_t agent_state;
        init_agent(&agent_state);
        tools_init_all();
        agent_state.tools = *get_registry();

        /* Discover and load plugins */
        const char *slermes_home = getenv("SLERMES_HOME");
        if (!slermes_home) slermes_home = getenv("HOME");
        if (slermes_home) {
            char pdir[4096];
            snprintf(pdir, sizeof(pdir), "%s/.slermes/plugins", slermes_home);
            plugin_registry_t *plugs = plugin_registry_new();
            if (plugs) {
                int n = plugin_registry_discover(plugs, pdir);
                /* Also scan source tree plugins directory for dev */
                char dev_pdir[4096];
                snprintf(dev_pdir, sizeof(dev_pdir), "%s/slermes-dev/C/src/plugins", slermes_home);
                n += plugin_registry_discover(plugs, dev_pdir);

                if (n > 0) {
                    fprintf(stderr, "[plugin] loaded %d plugin(s)\n", n);
                    plugin_registry_init_all(plugs);
                }
                agent_state.plugin_reg = plugs;
                /* Pass to memory system for plugin-backed memory */
                extern void memory_set_plugin_registry(void *reg);
                memory_set_plugin_registry(plugs);
            }
        }

        /* Initialize MCP server connections from config */
        mcp_init_all();

        memcpy(agent_state.llm.base_url, cfg.base_url, sizeof(agent_state.llm.base_url));
        memcpy(agent_state.llm.api_key, cfg.api_key, sizeof(agent_state.llm.api_key));
        memcpy(agent_state.llm.model, cfg.model, sizeof(agent_state.llm.model));
        memcpy(agent_state.llm.provider, cfg.provider, sizeof(agent_state.llm.provider));
        agent_state.llm.max_tokens = cfg.provider_cfg.max_tokens;
        agent_state.llm.temperature = cfg.provider_cfg.temperature;
        agent_state.llm.top_p = cfg.provider_cfg.top_p;
        agent_state.llm.stop_count = cfg.provider_cfg.stop_count;
        memcpy(agent_state.llm.stop_sequences, cfg.provider_cfg.stop_sequences,
               sizeof(agent_state.llm.stop_sequences));
        agent_state.llm.presence_penalty = cfg.provider_cfg.presence_penalty;
        agent_state.llm.frequency_penalty = cfg.provider_cfg.frequency_penalty;
        agent_state.llm.seed = cfg.provider_cfg.seed;
        agent_state.llm.logprobs = cfg.provider_cfg.logprobs;
        agent_state.llm.top_logprobs = cfg.provider_cfg.top_logprobs;
        memcpy(agent_state.llm.user, cfg.provider_cfg.user, sizeof(agent_state.llm.user));
        memcpy(agent_state.llm.service_tier, cfg.provider_cfg.service_tier,
               sizeof(agent_state.llm.service_tier));
        memcpy(agent_state.llm.reasoning_effort, cfg.provider_cfg.reasoning_effort,
               sizeof(agent_state.llm.reasoning_effort));
        memcpy(agent_state.llm.response_format, cfg.provider_cfg.response_format,
               sizeof(agent_state.llm.response_format));
        memcpy(agent_state.llm.metadata, cfg.provider_cfg.metadata,
               sizeof(agent_state.llm.metadata));
        memcpy(agent_state.llm.tool_choice, cfg.provider_cfg.tool_choice,
               sizeof(agent_state.llm.tool_choice));
        agent_state.llm.parallel_tool_calls = cfg.provider_cfg.parallel_tool_calls;
        agent_state.llm.max_tool_calls = cfg.provider_cfg.max_tool_calls;
        agent_state.llm.n = cfg.provider_cfg.n;
        agent_state.llm.top_k = cfg.provider_cfg.top_k;
        agent_state.llm.candidate_count = cfg.provider_cfg.candidate_count;
        agent_state.llm.json_mode = cfg.provider_cfg.json_mode;
        agent_state.llm.response_format_strict = cfg.provider_cfg.response_format_strict;
        memcpy(agent_state.llm.safety_settings, cfg.provider_cfg.safety_settings,
               sizeof(agent_state.llm.safety_settings));
        memcpy(agent_state.llm.extra_body, cfg.provider_cfg.extra_body,
               sizeof(agent_state.llm.extra_body));
        agent_state.max_iterations = cfg.max_turns;
        if (cfg.config_path[0])
            snprintf(agent_state.slermes_home, sizeof(agent_state.slermes_home), "%s", cfg.config_path);

        extern int tui_fullscreen_run(agent_state_t *);
        int ret = tui_fullscreen_run(&agent_state);
        agent_free(&agent_state);
        return ret;
    }
#else
    if (argc > 1 && (strcmp(argv[1], "--tui") == 0 || strcmp(argv[1], "tui") == 0)) {
        fprintf(stderr, "Error: --tui requires ncurses (compile with HAS_NCURSES_TUI)\n");
        return 1;
    }
#endif

    /* First-run welcome — check onboarding flag, show tips if never seen */
    {
        char welcome_path[1024];
        const char *home = getenv("SLERMES_HOME");
        if (!home) home = getenv("HOME");
        if (home) {
            snprintf(welcome_path, sizeof(welcome_path), "%s/.slermes/onboarding.json", home);
            if (!is_seen(welcome_path, "cli_welcome")) {
                printf("\n");
                printf("╔══════════════════════════════════════════════════════╗\n");
                printf("║           Welcome to Slermes C Agent!              ║\n");
                printf("╠══════════════════════════════════════════════════════╣\n");
                printf("║  Quick start:                                       ║\n");
                printf("║  • /help        — Show all slash commands           ║\n");
                printf("║  • /setup       — Interactive configuration wizard  ║\n");
                printf("║  • /doctor      — System diagnostics                ║\n");
                printf("║  • /dashboard   — Launch web dashboard              ║\n");
                printf("║  • /gateway     — Manage messaging gateway          ║\n");
                printf("╚══════════════════════════════════════════════════════╝\n");
                printf("\n");
                mark_seen(welcome_path, "cli_welcome");
            }
        }
    }

    /* Initialize MCP server connections from config before CLI starts */
    mcp_init_all();

    return cli_main(argc, argv);
}

#ifdef _WIN32
/* SDL_MAIN_HANDLED (defined project-wide) stops SDL from supplying WinMain,
 * so provide one that forwards to the real entry point. Without this the
 * GUI-subsystem link fails on an undefined WinMain. */
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nShowCmd)
{
    (void)hInst; (void)hPrev; (void)lpCmdLine; (void)nShowCmd;
    return main(__argc, __argv);
}
#endif
