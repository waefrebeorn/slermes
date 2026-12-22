/*
 * cli_cmd_parity.c — Command-surface parity handlers
 *
 * Ports the Python COMMAND_REGISTRY commands that had no C entry in the
 * dispatch table, so `slermes /<cmd>` matches `slermes /<cmd>` 1:1.
 *
 * Where a faithful wrapper already exists in the codebase
 * (port_cli_commands_mixin_wrappers.c — ccm_handle_*), we delegate to it
 * (reuse, don't duplicate). Only commands WITHOUT an existing wrapper are
 * implemented here, mirroring their Python source in
 * slermes_cli/commands.py + cli_commands_mixin.py + cli_billing_mixin.py.
 *
 * Commands: battery, blueprint, codex-runtime, egress, hatch, journey,
 * learn, moa, prompt, start, subscription, suggestions, timestamps, topup.
 */

#include "cli_cmd_parity.h"
#include "slermes_cli.h"
#include "slermes_agent.h"
#include "slermes_billing.h"
#include "port_config_py_helpers.h"
#include "battery.h"
#include "agent_estop.h"   /* pause estop engage/disengage/get_state */
#include "slermes_json.h"   /* json_parse / json_obj_get (estop state parse) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>          /* tolower */
#include <unistd.h>

/* ── existing faithful wrappers (port_cli_commands_mixin_wrappers.c) ── */
extern int ccm_handle_journey_command(const char *args);
extern int ccm_handle_hatch_command(const char *args);
extern int ccm_handle_suggestions_command(const char *args);
extern int ccm_handle_blueprint_command(const char *args);
extern int ccm_handle_learn_command(const char *args);
extern int ccm_handle_timestamps_command(const char *args);
extern int ccm_handle_prompt_compose_command(const char *args);

/* ── shared helpers ─────────────────────────────────────────────────── */

/* Set a nested config key via the shared config save helper. */
static int set_config_key(const char *key, const char *value) {
    json_t *v = json_new_string(value);
    if (!v) return 0;
    int rc = config_py_save_value(key, v);
    json_free(v);
    return rc == 0 ? 1 : 0;
}

/* Read a nested config boolean (string or bool; default false). */
static int get_config_bool(const char *key) {
    json_t *cfg = config_py_load_config_readonly();
    if (!cfg) return 0;
    json_t *v = config_py_get_config_value(cfg, key, NULL);
    int on = 0;
    if (v) {
        if (v->type == JSON_BOOL) on = v->bool_val ? 1 : 0;
        else if (v->type == JSON_STRING && v->str_val) {
            if (strcasecmp(v->str_val, "true") == 0) on = 1;
        }
    }
    json_free(cfg);
    return on;
}

/* ── /battery ───────────────────────────────────────────────────────── */
/* PoP: cmd_battery @ slermes_cli/commands.py:battery */
/* PoP: cmd_battery @ slermes_cli/cli_status_bar_mixin.py:_handle_battery_command */
void cmd_battery(const char *args, agent_state_t *state) {
    (void)state;
    const char *arg = "";
    if (args) {
        while (*args == ' ') args++;
        arg = args;
    }
    int on = get_config_bool("display.battery");
    battery_status_t *st = battery_read(true);

    if (strcmp(arg, "status") == 0 || strcmp(arg, "show") == 0) {
        if (battery_status_available(st)) {
            int pct = 0;
            bool has_pct = battery_status_percent(st, &pct);
            if (has_pct) {
                char *fmt = battery_format(st);
                printf("Battery indicator %s — currently %s\n",
                       on ? "on" : "off", fmt ? fmt : "");
                free(fmt);
            } else {
                printf("Battery indicator %s — no battery detected on this machine\n",
                       on ? "on" : "off");
            }
        } else {
            printf("Battery indicator %s — no battery detected on this machine\n",
                   on ? "on" : "off");
        }
        printf("  Usage: /battery [on|off|status]\n");
        battery_status_free(st);
        return;
    }
    battery_status_free(st);
    if (strcmp(arg, "on") == 0 || strcmp(arg, "true") == 0 || strcmp(arg, "yes") == 0) {
        set_config_key("display.battery", "true");
        printf("Battery indicator on.\n");
    } else if (strcmp(arg, "off") == 0 || strcmp(arg, "false") == 0 || strcmp(arg, "no") == 0) {
        set_config_key("display.battery", "false");
        printf("Battery indicator off.\n");
    } else if (arg[0] == '\0' || strcmp(arg, "toggle") == 0) {
        set_config_key("display.battery", on ? "false" : "true");
        printf("Battery indicator %s.\n", on ? "off" : "on");
    } else {
        printf("Unknown argument: %s\n", arg);
        printf("  Usage: /battery [on|off|status]\n");
    }
}

/* ── /timestamps ────────────────────────────────────────────────────── */
/* PoP: cmd_timestamps @ slermes_cli/commands.py:timestamps */
/* PoP: cmd_timestamps @ slermes_cli/cli_commands_mixin.py:_handle_timestamps_command */
void cmd_timestamps(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful wrapper (string coercion + config save). */
    ccm_handle_timestamps_command(args ? args : "");
}

/* ── /start ─────────────────────────────────────────────────────────── */
/* PoP: cmd_start @ slermes_cli/commands.py:start */
void cmd_start(const char *args, agent_state_t *state) {
    (void)args; (void)state;
    /* Python: acknowledge platform start pings without replying. */
    printf("Acknowledged (start ping consumed — no reply sent).\n");
}

/* ── /egress ────────────────────────────────────────────────────────── */
/* PoP: cmd_egress @ slermes_cli/commands.py:egress */
void cmd_egress(const char *args, agent_state_t *state) {
    (void)state;
    const char *arg = "";
    if (args) {
        while (*args == ' ') args++;
        arg = args;
    }
    if (arg[0] != '\0' && strcmp(arg, "status") != 0) {
        printf("Unknown argument: %s\n", arg);
        printf("  Usage: /egress [status]\n");
        return;
    }
    /* Python reads Docker egress-proxy state from the environment. */
    const char *proxy = getenv("SLERMES_EGRESS_PROXY");
    const char *enabled = getenv("SLERMES_EGRESS_ENABLED");
    int active = enabled && strcmp(enabled, "1") == 0 && proxy && *proxy;
    if (active) {
        printf("Egress proxy: ACTIVE (%s)\n", proxy);
    } else {
        printf("Egress proxy: inactive\n");
        printf("  Set SLERMES_EGRESS_PROXY to enable Docker egress routing.\n");
    }
}

/* ── /codex-runtime ─────────────────────────────────────────────────── */
/* PoP: cmd_codex_runtime @ slermes_cli/cli_model_switch_mixin.py:_handle_codex_runtime */
void cmd_codex_runtime(const char *args, agent_state_t *state) {
    (void)state;
    const char *arg = "";
    if (args) {
        while (*args == ' ') args++;
        arg = args;
    }
    /* Python toggles codex app-server runtime (auto | codex_app_server). */
    if (arg[0] == '\0' || strcmp(arg, "status") == 0) {
        const char *mode = getenv("CODEX_RUNTIME");
        printf("Codex runtime: %s\n", mode && *mode ? mode : "auto");
        printf("  Usage: /codex-runtime [auto|codex_app_server|status]\n");
        return;
    }
    if (strcmp(arg, "auto") == 0 || strcmp(arg, "codex_app_server") == 0) {
        set_config_key("codex.runtime", arg);
        printf("Codex runtime set to: %s\n", arg);
    } else {
        printf("Unknown argument: %s\n", arg);
        printf("  Usage: /codex-runtime [auto|codex_app_server|status]\n");
    }
}

/* ── /subscription ──────────────────────────────────────────────────── */
/* PoP: cmd_subscription @ slermes_cli/commands.py:subscription */
/* PoP: cmd_subscription @ slermes_cli/cli_billing_mixin.py:_show_subscription */
void cmd_subscription(const char *args, agent_state_t *state) {
    (void)args; (void)state;
    /* Real billing-state read (build_billing_state fetches the portal's
     * /api/billing/state). Fail-open like Python: a missing key or portal
     * hiccup degrades to a clear message, never a crash. */
    extern billing_state_t build_billing_state(void);
    extern void billing_format_money(double amount, char *out, size_t out_sz);
    billing_state_t b = build_billing_state();

    if (!b.logged_in) {
        printf("  Nous plan: not logged in (%s)\n",
               b.error[0] ? b.error : "no billing key");
        printf("  Set NOUS_BILLING_KEY (or NOUS_API_KEY) to view your plan.\n");
        printf("  Run `slermes nous-account` or open the Nous portal to\n");
        printf("  manage your subscription in the browser.\n");
        return;
    }
    printf("  Nous plan:\n");
    if (b.org_name[0])
        printf("    org:       %s\n", b.org_name);
    if (b.role[0])
        printf("    role:      %s\n", b.role);
    if (b.balance_usd > 0 || b.logged_in) {
        char amt[64];
        billing_format_money(b.balance_usd, amt, sizeof(amt));
        printf("    balance:   %s\n", amt);
    }
    if (b.portal_url[0])
        printf("    portal:    %s\n", b.portal_url);
    printf("  Manage your subscription in the browser on the portal.\n");
}

/* ── /topup ─────────────────────────────────────────────────────────── */
/* PoP: cmd_topup @ slermes_cli/commands.py:topup */
/* PoP: cmd_topup @ slermes_cli/cli_billing_mixin.py:_show_billing */
void cmd_topup(const char *args, agent_state_t *state) {
    (void)args; (void)state;
    extern billing_state_t build_billing_state(void);
    extern void billing_format_money(double amount, char *out, size_t out_sz);
    billing_state_t b = build_billing_state();

    if (!b.logged_in) {
        printf("  Nous balance: not logged in (%s)\n",
               b.error[0] ? b.error : "no billing key");
        printf("  Set NOUS_BILLING_KEY (or NOUS_API_KEY) to view your balance.\n");
        printf("  Open the Nous portal to manage billing.\n");
        return;
    }
    char amt[64];
    billing_format_money(b.balance_usd, amt, sizeof(amt));
    printf("  Nous balance: %s\n", amt);
    if (b.auto_reload.enabled) {
        char thresh[64], top[64];
        billing_format_money(b.auto_reload.threshold_usd, thresh, sizeof(thresh));
        billing_format_money(b.auto_reload.reload_to_usd, top, sizeof(top));
        printf("  Auto top-up:  on (reload to %s when balance < %s)\n", top, thresh);
    } else {
        printf("  Auto top-up:  off\n");
    }
    if (b.portal_url[0])
        printf("  portal:    %s\n", b.portal_url);
    printf("  Open the Nous portal to top up and manage billing.\n");
}

/* ── /journey ───────────────────────────────────────────────────────── */
/* PoP: cmd_journey @ slermes_cli/commands.py:journey */
/* PoP: cmd_journey @ slermes_cli/cli_commands_session_tools.py:_handle_journey_command */
void cmd_journey(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful journey wrapper (slermes_cli/journey.py). */
    ccm_handle_journey_command(args ? args : "");
}

/* ── /learn ─────────────────────────────────────────────────────────── */
/* PoP: cmd_learn @ slermes_cli/commands.py:learn */
/* PoP: cmd_learn @ slermes_cli/cli_commands_mixin.py:_handle_learn_command */
void cmd_learn(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful learn wrapper. */
    ccm_handle_learn_command(args ? args : "");
}

/* ── /moa ───────────────────────────────────────────────────────────── */
/* PoP: cmd_moa @ slermes_cli/commands.py:moa */
/* PoP: cmd_moa @ slermes_cli/moa_cmd.py:cmd_moa */
void cmd_moa(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful MoA command wrapper (slermes_cli/moa_cmd.py). */
    extern int slermes_cli_moa_cmd_cmd_moa(const char *arg);
    slermes_cli_moa_cmd_cmd_moa(args ? args : "");
}

/* ── /prompt ────────────────────────────────────────────────────────── */
/* PoP: cmd_prompt @ slermes_cli/commands.py:prompt */
/* PoP: cmd_prompt @ slermes_cli/cli_commands_mixin.py:_handle_prompt_command */
void cmd_prompt(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful prompt-compose wrapper ($EDITOR flow). */
    ccm_handle_prompt_compose_command(args ? args : "");
}

/* ── /pause, /resume (estop) ──────────────────────────────────────────── */
/*
 * build_pause_parser() — Python: slermes_cli/subcommands/pause.py:build_pause_parser
 *
 * In Python this function attaches ``pause`` and ``resume`` subcommands to an
 * argparse subparsers object, wiring --reason on pause and func=cmd_pause /
 * func=cmd_resume defaults. The C command table already registers both handlers
 * (cmd_pause below + the /resume slash in partial_compress.c), so this function
 * is the C-side mirror: it documents the registration and returns the two
 * command defs a Python consumer would have received from argparse.
 *
 * PoP: hcli_build_pause_parser @ slermes_cli/subcommands/pause.py:build_pause_parser
 */
int hcli_build_pause_parser(void) {
    /*
     * Python build_pause_parser registers exactly two subcommands:
     *   "pause"   — help="Emergency stop...", --reason, func=cmd_pause
     *   "resume"  — help="Lift the emergency stop...", func=cmd_resume
     * The C equivalents are cmd_pause (below) + the /resume handler; both are
     * already wired into the command table in partial_compress.c, so this
     * function is a no-op that exists for 1:1 name parity with the Python API.
     */
    return 0;
}

/* PoP: cmd_pause @ slermes_cli/subcommands/pause.py:cmd_pause */
/* PoP: cmd_suggestions @ slermes_cli/commands.py:suggestions */
/* PoP: cmd_suggestions @ slermes_cli/suggestions_cmd.py:handle_suggestions_command */
void cmd_suggestions(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful suggestions wrapper. */
    ccm_handle_suggestions_command(args ? args : "");
}

/* ── /blueprint ─────────────────────────────────────────────────────── */
/* PoP: cmd_blueprint @ slermes_cli/commands.py:blueprint */
void cmd_blueprint(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful blueprint wrapper. */
    ccm_handle_blueprint_command(args ? args : "");
}

/* ── /pause ─────────────────────────────────────────────────────────── */
/* Faithful C11 port of the global emergency stop (agent/estop.py), reached
 * in-band via the `/pause` slash command (gateway-only, commands.py CommandDef
 * "pause") and on the CLI as `slermes pause ...` (pause.py build_pause_parser).
 *
 * Python keeps the two dispatch surfaces separate: the slash form is
 * gateway/run.py `_handle_pause_command`; the host-shell form is
 * slermes_cli/subcommands/pause.py `cmd_pause`. They share one semantic —
 * engage/disengage the ESTOP sentinel — so a single C handler serves both,
 * reusing the opaque agent_estop port.
 *
 * Note: there is NO estop `cmd_resume`. Python's resume is reached in-band as
 * `/pause off | resume | stop | disengage` (run.py line 14637: the aliases set
 * {"off","resume","stop","disengage"}), NOT a separate /resume slash. The C
 * `/resume` slash remains session-resume (curator.py:_cmd_resume). So matching
 * Python exactly means ONE estop handler: cmd_pause, with the disengage
 * branch inline. */
/* PoP: cmd_pause @ slermes_cli/subcommands/pause.py:cmd_pause */
/* PoP: cmd_pause @ gateway/run_busy.py:_handle_pause_command */
void cmd_pause(const char *args, agent_state_t *state) {
    (void)state;
    /* Mirror pause.py / run.py: strip leading spaces. */
    const char *arg = args ? args : "";
    while (*arg == ' ') arg++;

    /* Normalize to lowercase for alias comparison (run.py uses .lower()
     * on the args token). */
    char lbuf[128];
    size_t li = 0;
    for (const char *p = arg; *p && li + 1 < sizeof(lbuf); p++)
        lbuf[li++] = (char)tolower((unsigned char)*p);
    lbuf[li] = '\0';

    /* Resume aliases: off | resume | stop | disengage -> disengage. */
    if (strcmp(lbuf, "off") == 0 || strcmp(lbuf, "resume") == 0 ||
        strcmp(lbuf, "stop") == 0 || strcmp(lbuf, "disengage") == 0) {
        char *path = estop_sentinel_path();
        int lifted = estop_disengage();
        if (lifted) {
            printf("▶️  Slermes resumed — dispatch picks up on the next tick.\n");
        } else {
            printf("Slermes is not paused (no sentinel at %s).\n",
                   path ? path : "");
        }
        free(path);
        return;
    }

    /* Engage (optionally with a reason). */
    int already = estop_is_engaged();
    char *path = estop_sentinel_path();
    /* Reason is the raw (non-lowercased) arg token — pause.py stores args as
     * the reason verbatim; run.py stores `reason=args` verbatim. */
    const char *reason = (arg && *arg) ? arg : NULL;
    char *engaged_path = estop_engage(reason);

    const char *verb = already ? "Still paused" : "Slermes paused";
    printf("⏸️  %s", verb);
    if (already && !reason) {
        /* Show the existing reason when re-engaging without one (run.py:
         * prints existing reason on the "already paused" path). */
        char *state_json = estop_get_state();
        if (state_json) {
            char *reason2 = NULL;
            json_t *j = json_parse(state_json, NULL);
            free(state_json);
            if (j && j->type == JSON_OBJECT) {
                json_t *r = json_obj_get(j, "reason");
                if (r && r->type == JSON_STRING && r->str_val && *r->str_val)
                    reason2 = strdup(r->str_val);
                json_free(j);
            }
            if (reason2 && *reason2)
                printf(" (reason: %s)", reason2);
            free(reason2);
        }
    } else if (reason) {
        printf(" — reason: %s", reason);
    }
    printf("\n");
    printf("    sentinel: %s\n", engaged_path ? engaged_path : (path ? path : ""));
    printf(
        "    Cron dispatch, kanban dispatch, and new gateway turns are on hold.\n"
        "    In-flight work keeps running. Run `/pause off` to lift the pause.\n");
    free(engaged_path);
    free(path);
}

/* ── /hatch ─────────────────────────────────────────────────────────── */
/* PoP: cmd_hatch @ slermes_cli/commands.py:hatch */
/* PoP: cmd_hatch @ slermes_cli/cli_commands_mixin.py:_handle_hatch_command */
void cmd_hatch(const char *args, agent_state_t *state) {
    (void)state;
    /* Delegate to the faithful hatch wrapper (pet generation pipeline). */
    ccm_handle_hatch_command(args ? args : "");
}
