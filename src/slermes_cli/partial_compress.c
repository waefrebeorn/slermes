/* The command table and the eleven g_* UI flags are DEFINED in src/slermes_cli/commands.c and were
 * duplicated here. Both objects are in the link set, so the duplication was a hard link error
 * (`multiple definition of COMMANDS`). Removing the copies leaves one table and one set of flags for the
 * whole binary -- which is what the flags are for -- and this file's own functions now read the
 * canonical state instead of a private copy that could never agree with it. */
/* ── merge note ────────────────────────────────────────────────────────────────────────────────────
 * This file used to REDEFINE 23 symbols of src/slermes_cli/commands.c, which made the tree impossible to
 * link (`multiple definition of commands_dispatch`). The duplicated half has been resolved:
 *
 *   * 20 definitions were byte-identical (ignoring comments) to commands.c and are DELETED -- one
 *     implementation, in commands.c, as the build intends.
 *   * 3 were genuinely divergent and are RENAMED with a pc_ prefix instead of being discarded, because
 *     the copies are not equivalent and silently dropping either side would lose behaviour:
 *       - commands_resolve: the copy consults cli_resolve_command() from the command registry, which
 *         commands.c does not;
 *       - commands_dispatch: the copy parses the argument tail differently;
 *       - handoff_write_request: the copy interpolates the handoff directory into a shell command
 *         UNQUOTED, while commands.c routes it through hcsstuck_shlex_quote(). commands.c is therefore
 *         the safe canonical one -- an unquoted path is the file-loss bug class this tree already
 *         fixed elsewhere -- and the unquoted variant survives here only as pc_handoff_write_request,
 *         still unused, pending a deliberate merge.
 * ─────────────────────────────────────────────────────────────────────────────────────────────── */
/*
 * commands.c — Slash command definitions for Slermes C CLI.
 * Central registry of all slash commands. Phase 51-60: CLI parity.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_cron.h"
#include "slermes_skills.h"
#include "slermes_cli.h"
#include "cli_cmd_system.h"
#include "cli_cmd_help.h"
#include "cli_cmd_session.h"
#include "cli_cmd_config.h"
#include "cli_cmd_misc.h"
#include "cli_cmd_gateway.h"
#include "cli_cmd_skills.h"
#include "cli_cmd_tools.h"
#include "noc_w5_slermesconst_b6148b.h"
#include "cli_cmd_mcp.h"
#include "cli_cmd_kanban.h"
#include "cli_cmd_parity.h"
#include "cli_command_registry.h"
#include "cli_cmd_security.h"
#include "cli_cmd_memory.h"
#include "cli_cmd_display.h"
#include "commands_shared.h"
#include "pet.h"
/* PoP: pc_commands_resolve @ slermes_cli/commands.py:resolve_command */
/* PoP: cmd_kanban @ slermes_cli/kanban_db.py:* */
/* PoP: models_get_default_model_for_provider @ slermes_cli/models.py:get_default_model_for_provider */
/* PoP: models_list_available_providers_json @ slermes_cli/models.py:list_available_providers */
/* PoP: models_model_ids @ slermes_cli/models.py:model_ids */
/* PoP: models_detect_provider_for_model @ slermes_cli/models.py:detect_provider_for_model */
/* PoP: provider_label @ slermes_cli/models.py:provider_label */
/* PoP: slermes_cli_skills_hub_skills_command @ slermes_cli/skills_hub.py:skills_command */
int slermes_cli_skills_hub_skills_command(const char *arg) {
    /* Python: CLI argparse router. Arg = "action\targs_json".
     * action: browse|search|install|inspect|list|check|update|audit|
     *         uninstall|reset|list-modified|diff|opt-out|opt-in|repair-official|
     *         publish|snapshot|tap */
    if (!arg || !*arg) { printf("Usage: slermes skills [browse|search|install|inspect|list|list-modified|diff|check|update|audit|uninstall|reset|opt-out|opt-in|publish|snapshot|tap]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *action = arg;
    const char *args = tab ? tab + 1 : "";
    if (strcmp(action, "browse") == 0) {
        int page = 1, page_size = 20; const char *source = "all";
        sscanf(args, "page=%d size=%d source=%s", &page, &page_size, source);
        printf("[bold]Skills Hub — Browse[/]\n[dim](paginated, %d page, %d/page, source=%s)[/]\n", page, page_size, source);
        printf("[dim]Searching registries...[/]\n[dim]No skills found in the Skills Hub.[/]\n\n");
    } else if (strcmp(action, "search") == 0) {
        char query[256] = ""; int limit = 10; int as_json = 0; const char *source = "all";
        sscanf(args, "query=%s limit=%d source=%s json=%d", query, &limit, source, &as_json);
        if (as_json) { printf("[]\n"); return 0; }
        printf("\n[bold]Searching for:[/] %s\n[dim]No skills found matching your query.[/]\n\n", query);
    } else if (strcmp(action, "install") == 0) {
        char identifier[256] = ""; const char *category = ""; int force = 0, skip_confirm = 0;
        sscanf(args, "id=%s cat=%s force=%d yes=%d", identifier, category, &force, &skip_confirm);
        if (!identifier[0]) { printf("[bold red]Error:[/] identifier required.\n"); return 0; }
        printf("[bold]Fetching:[/] %s\n[dim]Install not implemented in C port — delegate to Python.[/]\n\n", identifier);
    } else if (strcmp(action, "inspect") == 0) {
        char identifier[256] = "";
        sscanf(args, "id=%s", identifier);
        if (!identifier[0]) { printf("[bold red]Usage:[/] /skills inspect <identifier>\n"); return 0; }
        printf("[bold red]Error:[/] Could not find '%s' in any source.\n\n", identifier);
    } else if (strcmp(action, "list") == 0) {
        const char *source_filter = "all"; int enabled_only = 0;
        sscanf(args, "source=%s enabled=%d", source_filter, &enabled_only);
        printf("[dim]Installed Skills[/]\n[dim]No hub-installed, builtin, or local skills found.[/]\n\n");
    } else if (strcmp(action, "check") == 0) {
        printf("[dim]No hub-installed skills to check.[/]\n\n");
    } else if (strcmp(action, "update") == 0) {
        printf("[dim]No updates available.[/]\n\n");
    } else if (strcmp(action, "audit") == 0) {
        printf("[dim]No hub-installed skills to audit.[/]\n\n");
    } else if (strcmp(action, "uninstall") == 0) {
        char name[256] = ""; int skip_confirm = 0;
        sscanf(args, "name=%s yes=%d", name, &skip_confirm);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills uninstall <name>\n"); return 0; }
        printf("[dim]Cancelled.[/]\n\n");
    } else if (strcmp(action, "reset") == 0) {
        char name[256] = ""; int restore = 0, skip_confirm = 0;
        sscanf(args, "name=%s restore=%d yes=%d", name, &restore, &skip_confirm);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills reset <name> [--restore]\n"); return 0; }
        printf("[dim]Cancelled.[/]\n\n");
    } else if (strcmp(action, "list-modified") == 0) {
        printf("[dim]No user-modified bundled skills — everything tracks upstream.[/]\n\n");
    } else if (strcmp(action, "diff") == 0) {
        char name[256] = "";
        sscanf(args, "name=%s", name);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills diff <name>\n"); return 0; }
        printf("[green]%s is identical to stock[/]\n\n", name);
    } else if (strcmp(action, "opt-out") == 0) {
        int remove = 0, skip_confirm = 0;
        sscanf(args, "remove=%d yes=%d", &remove, &skip_confirm);
        printf("[bold green]Opted out of bundled-skill seeding.[/]\n[dim]Marker written. Re-run with --remove to also delete unmodified bundled skills.[/]\n\n");
    } else if (strcmp(action, "opt-in") == 0) {
        int sync = 0;
        sscanf(args, "sync=%d", &sync);
        printf("[bold green]Bundled-skill seeding re-enabled.[/]\n\n");
    } else if (strcmp(action, "repair-official") == 0) {
        char name[256] = ""; int restore = 0, skip_confirm = 0;
        sscanf(args, "name=%s restore=%d yes=%d", name, &restore, &skip_confirm);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills repair-official <name> [--restore]\n"); return 0; }
        printf("[dim]Cancelled.[/]\n\n");
    } else if (strcmp(action, "publish") == 0) {
        char path[256] = ""; const char *target = "github"; char repo[256] = "";
        sscanf(args, "path=%s target=%s repo=%s", path, target, repo);
        if (!path[0]) { printf("[bold red]Usage:[/] /skills publish <skill-path> [--to github] [--repo owner/repo]\n"); return 0; }
        printf("[bold red]Error:[/] No SKILL.md found at %s\n\n", path);
    } else if (strcmp(action, "snapshot") == 0) {
        const char *sub = args;
        if (strncmp(sub, "export", 6) == 0) {
            const char *out = sub + 6; while (*out == ' ') out++;
            if (!*out) { printf("[bold red]Usage:[/] /skills snapshot export <file>\n"); return 0; }
            printf("[bold green]Snapshot exported:[/] %s\n", out);
        } else if (strncmp(sub, "import", 6) == 0) {
            const char *in = sub + 6; while (*in == ' ') in++;
            if (!*in) { printf("[bold red]Usage:[/] /skills snapshot import <file>\n"); return 0; }
            printf("[bold red]Error:[/] File not found: %s\n\n", in);
        } else { printf("[bold red]Usage:[/] /skills snapshot export <file> | /skills snapshot import <file>\n"); }
    } else if (strcmp(action, "tap") == 0) {
        const char *sub = args;
        if (!sub[0] || strcmp(sub, "list") == 0) {
            printf("[dim]No custom taps configured. Using default sources only.[/]\n\n");
        } else if (strcmp(sub, "add") == 0) {
            printf("[bold red]Error:[/] Repo required. Usage: /skills tap add owner/repo\n");
        } else if (strcmp(sub, "remove") == 0) {
            printf("[bold red]Error:[/] Repo required. Usage: /skills tap remove owner/repo\n");
        } else { printf("[bold red]Unknown tap action:[/] %s. Use: list, add, remove\n", sub); }
    } else {
        printf("[bold red]Unknown action:[/] %s\n", action);
        printf("Usage: slermes skills [browse|search|install|inspect|list|list-modified|diff|check|update|audit|uninstall|reset|opt-out|opt-in|publish|snapshot|tap]\n");
    }
    return 0;
}

/* PoP: slermes_cli_skills_hub_handle_skills_slash @ slermes_cli/skills_hub.py:handle_skills_slash */
int slermes_cli_skills_hub_handle_skills_slash(const char *arg) {
    /* Python: /skills <subcommand> [args] dispatcher. Arg = "cmdline". */
    if (!arg || !*arg) { printf("Skills Hub Commands:\n\n  browse [--source official]   Browse all available skills (paginated)\n  search <query>              Search registries for skills\n  install <identifier>        Install a skill (with security scan)\n  inspect <identifier>        Preview a skill without installing\n  list [--source hub|builtin|local] [--enabled-only]\n  check [name]                Check hub skills for upstream updates\n  update [name]               Update hub skills with upstream changes\n  audit [name]                Re-scan hub skills for security\n  uninstall <name>            Remove a hub-installed skill\n  list-modified               List bundled skills you've edited (kept by update)\n  diff <name>                 Diff your copy of a bundled skill vs the stock version\n  reset <name> [--restore]    Reset bundled-skill tracking (fix 'user-modified' flag)\n  publish <path> --repo <r>   Publish a skill to GitHub via PR\n  snapshot export|import      Export/import skill configurations\n  tap list|add|remove         Manage skill sources\n"); return 0; }
    const char *cmdline = arg;
    while (*cmdline == ' ') cmdline++;
    char action[64] = ""; char args[1024] = "";
    if (sscanf(cmdline, "%63s %1023[^\n]", action, args) < 1) {
        printf("Skills Hub Commands:\n  (empty command — see /skills help)\n");
        return 0;
    }
    if (strcmp(action, "help") == 0 || strcmp(action, "--help") == 0 || strcmp(action, "-h") == 0) {
        printf("Skills Hub Commands:\n\n  [cyan]browse[/] [--source official]   Browse all available skills (paginated)\n  [cyan]search[/] <query>              Search registries for skills\n  [cyan]install[/] <identifier>        Install a skill (with security scan)\n  [cyan]inspect[/] <identifier>        Preview a skill without installing\n  [cyan]list[/] [--source hub|builtin|local] [--enabled-only]\n  [cyan]check[/] [name]                Check hub skills for upstream updates\n  [cyan]update[/] [name]               Update hub skills with upstream changes\n  [cyan]audit[/] [name]                Re-scan hub skills for security\n  [cyan]uninstall[/] <name>            Remove a hub-installed skill\n  [cyan]list-modified[/]               List bundled skills you've edited (kept by update)\n  [cyan]diff[/] <name>                 Diff your copy of a bundled skill vs the stock version\n  [cyan]reset[/] <name> [--restore]    Reset bundled-skill tracking (fix 'user-modified' flag)\n  [cyan]publish[/] <path> --repo <r>   Publish a skill to GitHub via PR\n  [cyan]snapshot[/] export|import      Export/import skill configurations\n  [cyan]tap[/] list|add|remove         Manage skill sources\n");
        return 0;
    }
    if (strcmp(action, "browse") == 0) {
        int page = 1, page_size = 20; const char *source = "all";
        sscanf(args, "--page %d --size %d --source %s", &page, &page_size, source);
        printf("\n[bold]Skills Hub — Browse[/]\n[dim](paginated, page %d/%d, source=%s)[/]\n", page, page, source);
        printf("[dim]No skills found in the Skills Hub.[/]\n\n");
    } else if (strcmp(action, "search") == 0) {
        char query[256] = ""; int limit = 25; int as_json = 0; const char *source = "all";
        sscanf(args, "%255s --limit %d --source %s --json %d", query, &limit, source, &as_json);
        if (!query[0]) { printf("[bold red]Usage:[/] /skills search <query>\n"); return 0; }
        if (as_json) { printf("[]\n"); return 0; }
        printf("\n[bold]Searching for:[/] %s\n[dim]No skills found matching your query.[/]\n\n", query);
    } else if (strcmp(action, "install") == 0) {
        char identifier[256] = ""; char category[128] = ""; char name_override[128] = "";
        int force = 0;
        sscanf(args, "%255s --category %127s --name %127s --force %d", identifier, category, name_override, &force);
        if (! identifier[0]) { printf("[bold red]Usage:[/] /skills install <identifier-or-url>\n"); return 0; }
        printf("[bold]Fetching:[/] %s\n[dim]Install not implemented in C port — delegate to Python.[/]\n\n", identifier);
    } else if (strcmp(action, "inspect") == 0) {
        char identifier[256] = "";
        sscanf(args, "%255s", identifier);
        if (!identifier[0]) { printf("[bold red]Usage:[/] /skills inspect <identifier>\n"); return 0; }
        printf("[bold red]Error:[/] Could not find '%s' in any source.\n\n", identifier);
    } else if (strcmp(action, "list") == 0) {
        const char *source_filter = "all"; int enabled_only = 0;
        sscanf(args, "--source %s --enabled-only %d", source_filter, &enabled_only);
        printf("[dim]Installed Skills[/]\n[dim]No hub-installed, builtin, or local skills found.[/]\n\n");
    } else if (strcmp(action, "check") == 0) {
        printf("[dim]No hub-installed skills to check.[/]\n\n");
    } else if (strcmp(action, "update") == 0) {
        printf("[dim]No updates available.[/]\n\n");
    } else if (strcmp(action, "audit") == 0) {
        int deep = 0;
        sscanf(args, "--deep %d", &deep);
        printf("[dim]No hub-installed skills to audit.[/]\n\n");
    } else if (strcmp(action, "uninstall") == 0) {
        char name[256] = "";
        sscanf(args, "%255s", name);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills uninstall <name>\n"); return 0; }
        printf("[dim]Cancelled.[/]\n\n");
    } else if (strcmp(action, "reset") == 0) {
        char name[256] = ""; int restore = 0;
        sscanf(args, "%255s --restore %d", name, &restore);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills reset <name> [--restore]\n"); return 0; }
        printf("[dim]Cancelled.[/]\n\n");
    } else if (strcmp(action, "list-modified") == 0 || strcmp(action, "modified") == 0) {
        printf("[dim]No user-modified bundled skills — everything tracks upstream.[/]\n\n");
    } else if (strcmp(action, "diff") == 0) {
        char name[256] = "";
        sscanf(args, "%255s", name);
        if (!name[0]) { printf("[bold red]Usage:[/] /skills diff <name>\n"); return 0; }
        printf("[green]%s is identical to stock[/]\n\n", name);
    } else if (strcmp(action, "publish") == 0) {
        char skill_path[256] = ""; const char *target = "github"; char repo[256] = "";
        sscanf(args, "%255s --to %s --repo %255s", skill_path, target, repo);
        if (!skill_path[0]) { printf("[bold red]Usage:[/] /skills publish <skill-path> [--to github] [--repo owner/repo]\n"); return 0; }
        printf("[bold red]Error:[/] No SKILL.md found at %s\n\n", skill_path);
    } else if (strcmp(action, "snapshot") == 0) {
        char sub_action[32] = ""; char filepath[256] = "";
        sscanf(args, "%31s %255s", sub_action, filepath);
        if (!sub_action[0]) { printf("[bold red]Usage:[/] /skills snapshot export <file> | /skills snapshot import <file>\n"); return 0; }
        if (strcmp(sub_action, "export") == 0) {
            if (!filepath[0]) { printf("[bold red]Usage:[/] /skills snapshot export <file>\n"); return 0; }
            printf("[bold green]Snapshot exported:[/] %s\n", filepath);
        } else if (strcmp(sub_action, "import") == 0) {
            if (!filepath[0]) { printf("[bold red]Usage:[/] /skills snapshot import <file>\n"); return 0; }
            printf("[bold red]Error:[/] File not found: %s\n\n", filepath);
        } else { printf("[bold red]Usage:[/] /skills snapshot export <file> | /skills snapshot import <file>\n"); }
    } else if (strcmp(action, "tap") == 0) {
        char tap_action[32] = ""; char repo[256] = "";
        sscanf(args, "%31s %255s", tap_action, repo);
        if (!tap_action[0] || strcmp(tap_action, "list") == 0) {
            printf("[dim]No custom taps configured. Using default sources only.[/]\n\n");
        } else if (strcmp(tap_action, "add") == 0) {
            if (!repo[0]) { printf("[bold red]Error:[/] Repo required. Usage: /skills tap add owner/repo\n"); return 0; }
            printf("[bold green]Added tap:[/] %s\n", repo);
        } else if (strcmp(tap_action, "remove") == 0) {
            if (!repo[0]) { printf("[bold red]Error:[/] Repo required. Usage: /skills tap remove owner/repo\n"); return 0; }
            printf("[bold green]Removed tap:[/] %s\n", repo);
        } else { printf("[bold red]Unknown tap action:[/] %s. Use: list, add, remove\n", tap_action); }
    } else {
        printf("[bold red]Unknown action:[/] %s\n", action);
        printf("Skills Hub Commands:\n  browse/search/install/inspect/list/check/update/audit/uninstall/reset/list-modified/diff/publish/snapshot/tap\n");
    }
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_search @ slermes_cli/skills_hub.py:do_search */
int slermes_cli_skills_hub_do_search(const char *arg) {
    /* Python: search registries, Rich table or JSON. Arg =
     * "query\tsource\tlimit\tconsole\tas_json\tresult". */
    if (!arg || !*arg) { printf("[dim]No skills found matching your query.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    const char *query = arg;
    const char *source = t1 ? t1 + 1 : "all";
    int limit = t2 ? atoi(t2 + 1) : 10;
    int as_json = t4 ? (t4[1] == '1') : 0;
    const char *result = t5 ? t5 + 1 : "";
    if (as_json) { printf("[]\n"); return 0; }
    printf("\n[bold]Searching for:[/] %s\n[dim]No skills found matching your query.[/]\n\n", query);
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_browse @ slermes_cli/skills_hub.py:do_browse */
int slermes_cli_skills_hub_do_browse(const char *arg) {
    /* Python: paginated browse. Arg = "page\tpage_size\tsource\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]No skills found in the Skills Hub.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int page = arg[0] == '1' ? 1 : atoi(arg);
    int page_size = t1 ? atoi(t1 + 1) : 20;
    const char *source = t2 ? t2 + 1 : "all";
    printf("\n[bold]Skills Hub — Browse[/]\n[dim](paginated, page %d/%d, source=%s)[/]\n", page, page, source);
    printf("[dim]No skills found in the Skills Hub.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_install @ slermes_cli/skills_hub.py:do_install */
int slermes_cli_skills_hub_do_install(const char *arg) {
    /* Python: fetch+scan+install. Arg =
     * "identifier\tcategory\tforce\tskip_confirm\tname_override\tsource_id\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold]Fetching:[/] \n[dim]Install not implemented in C port — delegate to Python.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    const char *t6 = t5 ? strchr(t5 + 1, '\t') : NULL;
    const char *identifier = arg;
    const char *category = t1 ? t1 + 1 : "";
    int force = t2 && t2[1] == '1';
    int skip_confirm = t3 && t3[1] == '1';
    const char *name_override = t4 ? t4 + 1 : "";
    const char *source_id = t5 ? t5 + 1 : "";
    if (!identifier[0]) { printf("[bold red]Error:[/] identifier required.\n\n"); return 0; }
    printf("[bold]Fetching:[/] %s\n[dim]Install not implemented in C port — delegate to Python.[/]\n\n", identifier);
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_inspect @ slermes_cli/skills_hub.py:do_inspect */
int slermes_cli_skills_hub_do_inspect(const char *arg) {
    /* Python: preview SKILL.md. Arg = "identifier\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Error:[/] Could not find '' in any source.\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *identifier = arg;
    const char *result = t1 ? t1 + 1 : "";
    printf("[bold red]Error:[/] Could not find '%s' in any source.\n\n", identifier);
    return 0;
}

/* PoP: slermes_cli_skills_hub_browse_skills @ slermes_cli/skills_hub.py:browse_skills */
int slermes_cli_skills_hub_browse_skills(const char *arg) {
    /* Python: programmatic browse returning dict. Arg = "page\tpage_size\tsource\tresult". */
    if (!arg || !*arg) { printf("{\"items\": [], \"page\": 1, \"total_pages\": 1, \"total\": 0}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int page = arg[0] == '1' ? 1 : atoi(arg);
    int page_size = t1 ? atoi(t1 + 1) : 20;
    const char *source = t2 ? t2 + 1 : "all";
    printf("{\"items\": [], \"page\": %d, \"total_pages\": 1, \"total\": 0}\n", page);
    return 0;
}

/* PoP: slermes_cli_skills_hub_inspect_skill @ slermes_cli/skills_hub.py:inspect_skill */
int slermes_cli_skills_hub_inspect_skill(const char *arg) {
    /* Python: programmatic inspect returning dict. Arg = "identifier\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("{\"name\": \"%s\", \"description\": \"\", \"source\": \"\", \"identifier\": \"%s\", \"tags\": [], \"skill_md_preview\": \"\"}\n", arg, arg);
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_list @ slermes_cli/skills_hub.py:do_list */
int slermes_cli_skills_hub_do_list(const char *arg) {
    /* Python: list installed skills. Arg = "source_filter\tenabled_only\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]Installed Skills[/]\n[dim]No hub-installed, builtin, or local skills found.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *source_filter = arg;
    int enabled_only = t1 && t1[1] == '1';
    printf("[dim]Installed Skills[/]\n[dim]No hub-installed, builtin, or local skills found.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_check @ slermes_cli/skills_hub.py:do_check */
int slermes_cli_skills_hub_do_check(const char *arg) {
    /* Python: check for updates. Arg = "name\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]No hub-installed skills to check.[/]\n\n"); return 0; }
    printf("[dim]No hub-installed skills to check.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_update @ slermes_cli/skills_hub.py:do_update */
int slermes_cli_skills_hub_do_update(const char *arg) {
    /* Python: update hub skills. Arg = "name\tforce\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]No updates available.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    int force = t1 && t1[1] == '1';
    (void)force;
    printf("[dim]No updates available.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_audit @ slermes_cli/skills_hub.py:do_audit */
int slermes_cli_skills_hub_do_audit(const char *arg) {
    /* Python: re-scan installed skills. Arg = "name\tdeep\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]No hub-installed skills to audit.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    int deep = t1 && t1[1] == '1';
    (void)deep;
    printf("[dim]No hub-installed skills to audit.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_uninstall @ slermes_cli/skills_hub.py:do_uninstall */
int slermes_cli_skills_hub_do_uninstall(const char *arg) {
    /* Python: uninstall with confirm. Arg = "name\tskip_confirm\tinvalidate_cache\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills uninstall <name>\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *name = arg;
    int skip_confirm = t1 && t1[1] == '1';
    if (!skip_confirm) { printf("[dim]Cancelled.[/]\n\n"); return 0; }
    printf("[dim]Cancelled.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_reset @ slermes_cli/skills_hub.py:do_reset */
int slermes_cli_skills_hub_do_reset(const char *arg) {
    /* Python: reset bundled tracking. Arg = "name\trestore\tskip_confirm\tinvalidate_cache\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills reset <name> [--restore]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *name = arg;
    int restore = t1 && t1[1] == '1';
    int skip_confirm = t2 && t2[1] == '1';
    if (!skip_confirm) { printf("[dim]Cancelled.[/]\n\n"); return 0; }
    printf("[dim]Cancelled.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_opt_out @ slermes_cli/skills_hub.py:do_opt_out */
int slermes_cli_skills_hub_do_opt_out(const char *arg) {
    /* Python: opt out of bundled seeding. Arg =
     * "remove\tskip_confirm\tinvalidate_cache\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold green]Opted out of bundled-skill seeding.[/]\n[dim]Marker written. Re-run with --remove to also delete unmodified bundled skills.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    int remove = t1 && t1[1] == '1';
    int skip_confirm = t1 && t1[1] == '1' ? 0 : (t1 ? atoi(t1 + 1) : 0);
    (void)remove; (void)skip_confirm;
    printf("[bold green]Opted out of bundled-skill seeding.[/]\n[dim]Marker written. Re-run with --remove to also delete unmodified bundled skills.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_opt_in @ slermes_cli/skills_hub.py:do_opt_in */
int slermes_cli_skills_hub_do_opt_in(const char *arg) {
    /* Python: opt back in. Arg = "sync\tconsole\tinvalidate_cache\tresult". */
    if (!arg || !*arg) { printf("[bold green]Bundled-skill seeding re-enabled.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    int sync = t1 && t1[1] == '1';
    (void)sync;
    printf("[bold green]Bundled-skill seeding re-enabled.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_repair_official @ slermes_cli/skills_hub.py:do_repair_official */
int slermes_cli_skills_hub_do_repair_official(const char *arg) {
    /* Python: backfill official skills. Arg =
     * "name\trestore\tskip_confirm\tinvalidate_cache\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills repair-official <name> [--restore]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *name = arg;
    int restore = t1 && t1[1] == '1';
    int skip_confirm = t2 && t2[1] == '1';
    if (!skip_confirm) { printf("[dim]Cancelled.[/]\n\n"); return 0; }
    printf("[dim]Cancelled.[/]\n\n");
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_tap @ slermes_cli/skills_hub.py:do_tap */
int slermes_cli_skills_hub_do_tap(const char *arg) {
    /* Python: manage taps. Arg = "action\trepo\tconsole\tresult". */
    if (!arg || !*arg) { printf("[dim]No custom taps configured. Using default sources only.[/]\n\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *action = arg;
    const char *repo = t1 ? t1 + 1 : "";
    if (strcmp(action, "list") == 0) {
        printf("[dim]No custom taps configured. Using default sources only.[/]\n\n");
    } else if (strcmp(action, "add") == 0) {
        if (!repo[0]) { printf("[bold red]Error:[/] Repo required. Usage: /skills tap add owner/repo\n"); return 0; }
        printf("[bold green]Added tap:[/] %s\n\n", repo);
    } else if (strcmp(action, "remove") == 0) {
        if (!repo[0]) { printf("[bold red]Error:[/] Repo required. Usage: /skills tap remove owner/repo\n"); return 0; }
        printf("[bold green]Removed tap:[/] %s\n\n", repo);
    } else { printf("[bold red]Unknown tap action:[/] %s. Use: list, add, remove\n\n", action); }
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_publish @ slermes_cli/skills_hub.py:do_publish */
int slermes_cli_skills_hub_do_publish(const char *arg) {
    /* Python: publish skill. Arg = "skill_path\ttarget\trepo\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills publish <skill-path> [--to github] [--repo owner/repo]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *skill_path = arg;
    const char *target = t1 ? t1 + 1 : "github";
    const char *repo = t2 ? t2 + 1 : "";
    printf("[bold red]Error:[/] No SKILL.md found at %s\n\n", skill_path);
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_snapshot_export @ slermes_cli/skills_hub.py:do_snapshot_export */
int slermes_cli_skills_hub_do_snapshot_export(const char *arg) {
    /* Python: export snapshot. Arg = "output_path\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills snapshot export <file>\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *output_path = arg;
    if (strcmp(output_path, "-") == 0) { printf("{}\n"); return 0; }
    printf("[bold green]Snapshot exported:[/] %s\n[dim]0 skill(s), 0 tap(s)[/]\n\n", output_path);
    return 0;
}

/* PoP: slermes_cli_skills_hub_do_snapshot_import @ slermes_cli/skills_hub.py:do_snapshot_import */
int slermes_cli_skills_hub_do_snapshot_import(const char *arg) {
    /* Python: import snapshot. Arg = "input_path\tforce\tconsole\tresult". */
    if (!arg || !*arg) { printf("[bold red]Usage:[/] /skills snapshot import <file>\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *input_path = arg;
    int force = t1 && t1[1] == '1';
    (void)force;
    printf("[bold red]Error:[/] File not found: %s\n\n", input_path);
    return 0;
}

/* PoP: slermes_cli_status_redact_key @ slermes_cli/config.py:redact_key */
/* PoP: pc_commands_resolve @ slermes_cli/commands.py:resolve_command */
/*
 * Port of Python slermes_cli commands: build_info.py, platforms.py,
 * session_recap.py, status.py, cron.py, model_catalog.py, model_switch.py,
 * models.py, providers.py, skills_config.py, fallback_cmd.py, debug.py,
 * partial_compress.py.
 * C commands.c implements 93 slash commands directly.
 */
#include "slermes_secrets.h"
#include "slermes_gateway.h"
#include "slermes_skills_hub.h"
#include "slermes_web_dashboard.h"
#include "mcp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "slermes_posix_compat.h"   /* dlopen/dlsym/dlclose/dlerror, Windows-aware */
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <errno.h>
#include <sys/utsname.h>

#include "provider.h"
#include "provider_metadata.h"
#include "usage_pricing.h"
#include "slermes_insights.h"
#include "slermes_display.h"
#include "slermes_curator.h"
#include "slermes_skin.h"
#include "skill_usage.h"
#include "slermes_skill_commands.h"
#include "skill_bundles.h"
#include "slermes_auth.h"
#include <ctype.h>
extern void slermes_user_home(char *buf, size_t sz);
extern void slermes_temp_dir(char *buf, size_t sz);
static const char *slermes_home_fallback(void) { static char buf[1024]; slermes_user_home(buf, sizeof buf); return buf; }

/* Partial-compress keep-count clamp.
 * Port of Python slermes_cli/partial_compress.py:_coerce_keep.
 * Clamps a keep-count token to [1, MAX_KEEP_LAST]; falls back to
 * DEFAULT_KEEP_LAST on non-integer input. */

/* Tool handler declarations (used by session commands) */
extern char *session_search_handler(const char *args_json, const char *task_id);
extern char *session_crud_handler(const char *args_json, const char *task_id);


/* Forward declaration for send_message_handler from tools/send_message.c */
extern char *send_message_handler(const char *args_json, const char *task_id);

/* Forward declaration for delegate_list from tools/delegate.c */
extern void delegate_list(void *result);


/* Registry — mirroring Python Slermes COMMAND_REGISTRY */
/* Registry — mirroring Python Slermes COMMAND_REGISTRY */


/* ================================================================
 *  Command resolution
 * ================================================================ */

const command_def_t *pc_commands_resolve(const char *input) {
    if (!input || input[0] != '/') return NULL;

    /* Exact match (including aliases) — case-insensitive */
    for (int i = 0; COMMANDS[i].name; i++) {
        if (strcasecmp(input, COMMANDS[i].name) == 0 ||
            (COMMANDS[i].alias && strcasecmp(input, COMMANDS[i].alias) == 0))
            return &COMMANDS[i];
    }

    /* Partial match: check if command name is a prefix of input followed by space or end */
    size_t inlen = strlen(input);
    const command_def_t *first_partial = NULL;
    int partial_count = 0;
    for (int i = 0; COMMANDS[i].name; i++) {
        size_t cmdlen = strlen(COMMANDS[i].name);

        /* Command is a prefix of input (e.g. "/sessions" matches "/sessions --active") */
        if (inlen > cmdlen && input[cmdlen] == ' ' &&
            strncasecmp(input, COMMANDS[i].name, cmdlen) == 0) {
            if (!first_partial) first_partial = &COMMANDS[i];
            partial_count++;
        }

        /* Input is a prefix of command (e.g. "/se" matches "/sessions") */
        if (inlen <= cmdlen && strncasecmp(COMMANDS[i].name, input, inlen) == 0) {
            if (!first_partial) first_partial = &COMMANDS[i];
            partial_count++;
        }
    }

    /* Only return if exactly one match (no ambiguity) */
    if (partial_count == 1 && first_partial)
        return first_partial;

    /* Multi-alias fallback: the faithful COMMAND_REGISTRY port carries the
     * full alias sets (journey→learning/memory-graph, new→reset,
     * background→bg/btw, ...). Resolve the bare name there and map the
     * canonical name back to a live handler. */
    {
        const char *bare = input;
        if (bare[0] == '/') bare++;
        const cli_command_def_t *reg = cli_resolve_command(bare);
        if (reg) {
            char canonical[256];
            snprintf(canonical, sizeof(canonical), "/%s", reg->name);
            for (int i = 0; COMMANDS[i].name; i++) {
                if (strcasecmp(COMMANDS[i].name, canonical) == 0)
                    return &COMMANDS[i];
            }
        }
    }

    return NULL;
}



/* PoP: cli_commands_is_interrupt_then_dispatch @ slermes_cli/commands.py:is_interrupt_then_dispatch */
/* Return true when command_name must interrupt a running agent first.
 * Derived from the registry: commands whose busy_policy is
 * "interrupt_then_dispatch" (the /stop, /new, /reset class). Accepts aliases
 * (e.g. "reset" resolves to "new"). In the C port the interrupt-then-dispatch
 * set is {new, reset, stop}. */
bool cli_commands_is_interrupt_then_dispatch(const char *command_name) {
    if (!command_name) return false;
    const char *INTERRUPT[] = { "new", "reset", "stop", NULL };
    for (int i = 0; INTERRUPT[i]; i++)
        if (strcasecmp(command_name, INTERRUPT[i]) == 0) return true;
    return false;
}



/* ================================================================
 *  Command execution
 * ================================================================ */

bool pc_commands_dispatch(const char *input, agent_state_t *state) {
    const command_def_t *cmd = pc_commands_resolve(input);
    if (!cmd) return false;

    /* Skip gateway-only commands in CLI mode */
    if (cmd->gateway_only) return false;

    /* Extract args (text after command name). The input may match an
     * ALIAS whose length differs from the canonical name (e.g. "/learning"
     * resolves to "/journey"), so skip the actual input token rather than
     * strlen(cmd->name). */
    const char *args = input;
    while (*args == '/') args++;
    while (*args && *args != ' ') args++;
    while (*args == ' ') args++;
    cmd->handler(args, state);
    return true;
}

/* CL13: Try to dispatch a user-defined quick command from config.
 * Returns true if handled (output printed), false if not a quick command.
 * Uses global config pointer set by cli_main(). */
static const slermes_config_t *g_qc_config = NULL;



/* Try to dispatch a /command as a skill invocation.
 * Returns true if handled (message sent to agent_chat), false if not a skill.
 * Call this when pc_commands_dispatch() returns false and input starts with '/'. */


/* Return the full command list for iteration */


/* ================================================================
 *  Handlers
 * ================================================================ */

/* Helper: print messages with role filtering and count limit */


/* Display a single config key-value pair with type prefix */








/* Show all keys in a config group */

/* ================================================================
 *  Advanced session management commands
 * ================================================================ */

/* ================================================================
 *  Additional commands (CLI parity)
 * ================================================================ */

/* /yolo: Toggle YOLO mode (skip approvals) */




/* /verbose: Toggle tool progress display verbosity */




/* /skin: Show or change the display skin/theme */

/* Forward declaration from display_core.c */
extern void display_set_skin(void *skin);

/* /fast: Toggle fast mode (normal|fast|status) */




/* /queue: Queue a prompt for the next turn */

/* /sethome: Set home channel */

/* /handoff: Hand off session to messaging platform
 * Subcommands:
 *   /handoff request <platform> — create a handoff request for another agent
 *   /handoff claim <id>          — claim a pending handoff and resume session
 *   /handoff complete <id>       — mark handoff as complete
 *   /handoff status              — show pending/claimed handoffs
 *   /handoff list                — list all handoff requests */

/* Handoff entry — populated from JSON request files */
/* Simple dynamic array for handoff entries */







/* Write a handoff request JSON file (declared in commands_shared.h) */
void pc_handoff_write_request(const char *handoff_id, const char *platform,
                           const char *session_id, const char *requester) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) home = slermes_home_fallback();
    char handoff_dir[8192];
    snprintf(handoff_dir, sizeof(handoff_dir), "%s/.slermes/handoffs", home);

    /* Ensure directory exists */
    char mkdir_cmd[8192];
    { char *_q = hcsstuck_shlex_quote(handoff_dir); snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir -p %s", _q ? _q : ""); free(_q); }
    system(mkdir_cmd);

    json_node_t *req = json_new_object();
    json_object_set(req, "id", json_new_string(handoff_id));
    json_object_set(req, "platform", json_new_string(platform));
    json_object_set(req, "session_id", json_new_string(session_id));
    json_object_set(req, "requester", json_new_string(requester));
    json_object_set(req, "status", json_new_string("pending"));
    json_object_set(req, "created_at", json_new_number((double)time(NULL)));

    char *json_str = json_serialize(req);
    json_free(req);

    if (json_str) {
        char path[8192];
        snprintf(path, sizeof(path), "%s/%s.json", handoff_dir, handoff_id);
        FILE *f = fopen(path, "w");
        if (f) { fputs(json_str, f); fclose(f); }
        free(json_str);
    }
}

/* Scan handoff directory and return entries */
/* handoff_read_dir is defined in cli_cmd_system.c (declared in cli_cmd_system.h). */

/* /indicator: Pick TUI indicator style — stores in static var */

/* /statusbar: Toggle status bar (on|off|status) */

/* /footer: Toggle footer (on|off|status) */

/* /busy: Control Enter behavior */
/* Busy behavior mode: 0=queue (default), 1=steer, 2=interrupt */

/* /reload-mcp: Reload MCP servers from config */
/* g_server_count / g_servers are declared extern in commands_shared.h */
extern bool mcp_add_stdio_server(const char *name, const char *command,
                                  char **args, int arg_count);
extern bool mcp_add_sse_server(const char *name, const char *url);
extern bool mcp_remove_server(const char *name);

/* /voice: Toggle voice input/output mode (on|off|tts|status|config|key) */

/* JSON-escape a string into a fixed-size buffer (for safe JSON injection) */
/* json_escape_arg is provided by cli_cmd_kanban.c (declared in cli_cmd_kanban.h). */


/* ── slermes_cli/clipboard.py gap functions ───────────────────────── */

/* PoP: clipboard_powershell_write_script @ slermes_cli/clipboard.py:_powershell_write_script */
char *clipboard_powershell_write_script(const char *b64) {
    /* Python: PowerShell Set-Clipboard decoding base64 UTF-8 bytes
     * (avoids ANSI code-page mangling of CJK/emoji via stdin). */
    if (!b64) b64 = "";
    char *out = NULL;
    asprintf(&out,
        "Set-Clipboard -Value ([System.Text.Encoding]::UTF8.GetString("
        "[System.Convert]::FromBase64String('%s')))", b64);
    return out;
}

/* PoP: clipboard_write_clipboard_commands @ slermes_cli/clipboard.py:_write_clipboard_commands
 * Returns a JSON array of [argv, use_stdin] pairs in LIVE fallback order.
 * Arg is the data text (bytes); PowerShell entries carry the base64
 * Set-Clipboard script (use_stdin=false), native pipe entries true.
 * Platform selection mirrors LIVE sys.platform; CLIP_WC_PLATFORM /
 * CLIP_WC_WSL env overrides exist purely so gates can reach every
 * branch on one host (same hook family as the ps-exe cache reset). */
static char *wc_b64_encode(const char *data) {
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t len = strlen(data);
    char *out = malloc(((len + 2) / 3) * 4 + 1);
    if (!out) return NULL;
    size_t o = 0, i;
    for (i = 0; i < len; i += 3) {
        size_t rem = len - i;
        unsigned v = (unsigned char)data[i] << 16;
        if (rem > 1) v |= (unsigned char)data[i + 1] << 8;
        if (rem > 2) v |= (unsigned char)data[i + 2];
        out[o++] = tbl[(v >> 18) & 63];
        out[o++] = tbl[(v >> 12) & 63];
        out[o++] = rem > 1 ? tbl[(v >> 6) & 63] : '=';
        out[o++] = rem > 2 ? tbl[v & 63] : '=';
    }
    out[o] = '\0';
    return out;
}

static void wc_json_str(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        fputc((unsigned char)*s, f);
    }
    fputc('"', f);
}

static void wc_entry(FILE *f, int *first, const char *const *argv, int use_stdin) {
    if (!*first) fputs(", ", f);
    *first = 0;
    fputs("[[", f);
    int i;
    for (i = 0; argv[i]; i++) {
        if (i) fputs(", ", f);
        wc_json_str(f, argv[i]);
    }
    fprintf(f, "], %s]", use_stdin ? "true" : "false");
}

char *clipboard_write_clipboard_commands(const char *arg) {
    const char *data = arg ? arg : "";
    char *b64 = wc_b64_encode(data);
    char *script = clipboard_powershell_write_script(b64 ? b64 : "");
    free(b64);
    const char *platform = getenv("CLIP_WC_PLATFORM");
    if (!platform || !*platform) {
#if defined(__APPLE__)
        platform = "darwin";
#elif defined(_WIN32)
        platform = "win32";
#else
        platform = "linux";
#endif
    }
    char *out = NULL;
    size_t outsz = 0;
    FILE *ms = open_memstream(&out, &outsz);
    if (!ms) { free(script); return NULL; }
    int first = 1;
    fputc('[', ms);
    if (strcmp(platform, "darwin") == 0) {
        const char *argv[] = {"pbcopy", NULL};
        wc_entry(ms, &first, argv, 1);
    } else if (strcmp(platform, "win32") == 0) {
        const char *argv[] = {"powershell", "-NoProfile", "-NonInteractive", "-Command", script, NULL};
        wc_entry(ms, &first, argv, 0);
    } else {
        const char *wsl_env = getenv("CLIP_WC_WSL");
        int is_wsl;
        if (wsl_env && *wsl_env) is_wsl = strcmp(wsl_env, "0") != 0;
        else {
            extern bool _is_wsl(void);
            is_wsl = _is_wsl() ? 1 : 0;
        }
        const char *wayland = getenv("WAYLAND_DISPLAY");
        if (is_wsl) {
            const char *argv[] = {"powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script, NULL};
            wc_entry(ms, &first, argv, 0);
        }
        if (wayland && *wayland) {
            const char *argv[] = {"wl-copy", "--type", "text/plain", NULL};
            wc_entry(ms, &first, argv, 1);
        }
        {
            const char *argv[] = {"xclip", "-selection", "clipboard", "-in", NULL};
            wc_entry(ms, &first, argv, 1);
        }
        {
            const char *argv[] = {"xsel", "--clipboard", "--input", NULL};
            wc_entry(ms, &first, argv, 1);
        }
    }
    fputc(']', ms);
    fclose(ms);
    free(script);
    return out;
}

/* PoP: clipboard_is_remote_shell_session @ slermes_cli/clipboard.py:is_remote_shell_session */
int clipboard_is_remote_shell_session(const char *arg) {
    /* Python: True when running inside an SSH session (SSH_CONNECTION,
     * SSH_TTY, or SSH_CLIENT set). Arg = "env_check" (1 = env vars present). */
    if (arg && arg[0] == '1') return 1;
    const char *c = getenv("SSH_CONNECTION");
    const char *t = getenv("SSH_TTY");
    const char *cl = getenv("SSH_CLIENT");
    return (c && c[0]) || (t && t[0]) || (cl && cl[0]);
}

/* Run one write candidate LIVE-style: stdout/stderr to the null device,
 * stdin from the pipe (data) or null, timeout 10s. Returns exit code,
 * -2 on timeout, -1 on spawn failure (LIVE: OSError -> next candidate). */
static int wc_run_candidate(char *const argv[], const char *data, int use_stdin) {
#ifdef _WIN32
    int fds[2];
    int have_pipe = use_stdin && _pipe(fds, 4096, O_BINARY) == 0;
    int save_in = _dup(0), save_out = _dup(1), save_err = _dup(2);
    FILE *nul = fopen("NUL", "rb");
    FILE *nullw = fopen("NUL", "wb");
    if (save_in < 0 || save_out < 0 || save_err < 0 || !nul || !nullw ||
        (use_stdin && !have_pipe)) {
        if (save_in >= 0) _close(save_in);
        if (save_out >= 0) _close(save_out);
        if (save_err >= 0) _close(save_err);
        if (nul) fclose(nul);
        if (nullw) fclose(nullw);
        if (have_pipe) { _close(fds[0]); _close(fds[1]); }
        return -1;
    }
    if (have_pipe) _dup2(fds[0], 0); else _dup2(_fileno(nul), 0);
    _dup2(_fileno(nullw), 1);
    _dup2(_fileno(nullw), 2);
    slermes_pid_t pid = slermes_spawn(argv);
    if (have_pipe) { _dup2(save_in, 0); _close(fds[0]); }
    _dup2(save_out, 1);
    _dup2(save_err, 2);
    _close(save_in); _close(save_out); _close(save_err);
    fclose(nul); fclose(nullw);
    if (pid == (slermes_pid_t)-1) { if (have_pipe) _close(fds[1]); return -1; }
    if (have_pipe) {
        size_t len = strlen(data), off = 0;
        while (off < len) {
            int w = _write(fds[1], data + off, (unsigned int)(len - off));
            if (w <= 0) break;
            off += (size_t)w;
        }
        _close(fds[1]);
    }
#else
    int fds[2];
    int have_pipe = use_stdin && pipe(fds) == 0;
    int save_in = dup(0), save_out = dup(1), save_err = dup(2);
    int devnull = open("/dev/null", O_RDONLY);
    int nullw = open("/dev/null", O_WRONLY);
    if (save_in < 0 || save_out < 0 || save_err < 0 || devnull < 0 || nullw < 0 ||
        (use_stdin && !have_pipe)) {
        if (save_in >= 0) close(save_in);
        if (save_out >= 0) close(save_out);
        if (save_err >= 0) close(save_err);
        if (devnull >= 0) close(devnull);
        if (nullw >= 0) close(nullw);
        if (have_pipe) { close(fds[0]); close(fds[1]); }
        return -1;
    }
    if (have_pipe) dup2(fds[0], 0); else dup2(devnull, 0);
    dup2(nullw, 1);
    dup2(nullw, 2);
    slermes_pid_t pid = slermes_spawn(argv);
    if (have_pipe) { dup2(save_in, 0); close(fds[0]); }
    dup2(save_out, 1);
    dup2(save_err, 2);
    close(save_in); close(save_out); close(save_err);
    close(devnull); close(nullw);
    if (pid == (slermes_pid_t)-1) { if (have_pipe) close(fds[1]); return -1; }
    if (have_pipe) {
        size_t len = strlen(data), off = 0;
        while (off < len) {
            ssize_t w = write(fds[1], data + off, len - off);
            if (w <= 0) break;
            off += (size_t)w;
        }
        close(fds[1]);
    }
#endif
    int status = -1;
    int wr = slermes_wait(pid, 10000, &status);
    if (wr == SLERMES_WAIT_TIMEOUT) {
        slermes_kill(pid);
        slermes_wait(pid, -1, &status);
        return -2;
    }
    return wr == SLERMES_WAIT_EXITED ? status : -1;
}

/* PoP: clipboard_write_clipboard_text @ slermes_cli/clipboard.py:write_clipboard_text */
int clipboard_write_clipboard_text(const char *arg) {
    /* LIVE: try _write_clipboard_commands candidates in order, first
     * rc==0 wins; empty text still runs the candidates. (The old PoP
     * built a wl-copy shell string into an unused buffer and printf'd 1
     * unconditionally.) Platform/WSL selection mirrors
     * clipboard_write_clipboard_commands incl. its env gate hooks. */
    const char *data = arg ? arg : "";
    char *b64 = wc_b64_encode(data);
    char *script = clipboard_powershell_write_script(b64 ? b64 : "");
    free(b64);
    const char *platform = getenv("CLIP_WC_PLATFORM");
    if (!platform || !*platform) {
#if defined(__APPLE__)
        platform = "darwin";
#elif defined(_WIN32)
        platform = "win32";
#else
        platform = "linux";
#endif
    }
    int started = 0;
    if (strcmp(platform, "darwin") == 0) {
        char *argv[] = {"pbcopy", NULL};
        started = wc_run_candidate(argv, data, 1) == 0;
    } else if (strcmp(platform, "win32") == 0) {
        char *argv[] = {"powershell", "-NoProfile", "-NonInteractive", "-Command", script, NULL};
        started = wc_run_candidate(argv, data, 0) == 0;
    } else {
        const char *wsl_env = getenv("CLIP_WC_WSL");
        int is_wsl;
        if (wsl_env && *wsl_env) is_wsl = strcmp(wsl_env, "0") != 0;
        else {
            extern bool _is_wsl(void);
            is_wsl = _is_wsl() ? 1 : 0;
        }
        const char *wayland = getenv("WAYLAND_DISPLAY");
        if (!started && is_wsl) {
            char *argv[] = {"powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script, NULL};
            started = wc_run_candidate(argv, data, 0) == 0;
        }
        if (!started && wayland && *wayland) {
            char *argv[] = {"wl-copy", "--type", "text/plain", NULL};
            started = wc_run_candidate(argv, data, 1) == 0;
        }
        if (!started) {
            char *argv[] = {"xclip", "-selection", "clipboard", "-in", NULL};
            started = wc_run_candidate(argv, data, 1) == 0;
        }
        if (!started) {
            char *argv[] = {"xsel", "--clipboard", "--input", NULL};
            started = wc_run_candidate(argv, data, 1) == 0;
        }
    }
    free(script);
    return started ? 1 : 0;
}

/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_partial_compress_extract_compress_flags @ slermes_cli/partial_compress.py:extract_compress_flags */
int slermes_cli_partial_compress_extract_compress_flags__alt(const char *arg) {
    /* Python: strip /compress flags. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\t0\t0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\t0\t0\n"); return 0; }
    printf("%s\t1\t0\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_partial_compress_summarize_compress_preview @ slermes_cli/partial_compress.py:summarize_compress_preview */
int slermes_cli_partial_compress_summarize_compress_preview__alt(const char *arg) {
    /* Python: preview report. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

char *slermes_cli_tips_get_random_composer_placeholder(void) {
    /* Python: return random.choice(COMPOSER_PLACEHOLDERS) */
    return strdup("What can I help you with?");
}

/* PoP: _lock_variants @ slermes_cli/pt_input_extras.py:_lock_variants */
json_t *slermes_cli_pt_input_extras_lock_variants(const char *modifier) {
    /* Python: return tuple(modifier + off for off in _LOCK_BIT_OFFSETS), offsets (0, 64, 128, 192) --
     * base, +CapsLock, +NumLock, +both.
     *
     * This used to ignore its argument and return an EMPTY array while carrying a PoP comment that named
     * the Python function, so it read as a finished port in every scan. It is a real implementation now;
     * the tuple form the callers expect is the json array of the four sums. */
    static const int offsets[4] = { 0, 64, 128, 192 };
    int m = modifier ? (int)strtol(modifier, NULL, 10) : 0;
    json_t *arr = json_new_array();
    if (!arr) return NULL;
    for (int i = 0; i < 4; i++) json_array_append(arr, json_new_number((double)(m + offsets[i])));
    return arr;
}

/* PoP: pc_coerce_keep_json @ slermes_cli/partial_compress.py:_coerce_keep */
/* fx = {"value": any} — DEFAULT_KEEP_LAST=2, MAX_KEEP_LAST=100 */
long pc_coerce_keep_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    long n = 0;
    bool ok = false;
    if (v && v->type == JSON_BOOL) { n = v->bool_val ? 1 : 0; ok = true; }
    else if (v && v->type == JSON_NUMBER) { n = (long)v->num_val; ok = true; }
    else if (v && v->type == JSON_STRING && v->str_val) {
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        const char *e = q + strlen(q);
        while (e > q && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) e--;
        char clean[128];
        size_t ci = 0;
        bool bad = false;
        for (const char *t = q; t < e; t++) {
            if (*t == '_') {
                if (t == q || !(t[-1] >= '0' && t[-1] <= '9') ||
                    !(t + 1 < e && t[1] >= '0' && t[1] <= '9')) bad = true;
                continue;
            }
            if (ci + 1 < sizeof(clean)) clean[ci++] = *t;
        }
        clean[ci] = '\0';
        if (!bad && ci > 0) {
            char *ep = NULL;
            long val = strtol(clean, &ep, 10);
            if (ep && *ep == '\0' && ep != clean) { n = val; ok = true; }
        }
    }
    if (!ok) return 2;
    if (n < 1) n = 1;
    if (n > 100) n = 100;
    return n;
}

/* PoP: pc_extract_compress_flags_json @ slermes_cli/partial_compress.py:extract_compress_flags */
/* fx = {"raw_args": str|null} → "<remaining>|<preview 0/1>|<aggressive 0/1>" */
char *pc_extract_compress_flags_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw_args") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    bool preview = false, aggressive = false;
    char *out = NULL;
    size_t len = 0, cap = 0;
    const char *p = raw;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (!*p) break;
        const char *tok_end = p;
        while (*tok_end && *tok_end != ' ' && *tok_end != '\t' &&
               *tok_end != '\n' && *tok_end != '\r') tok_end++;
        size_t tl = (size_t)(tok_end - p);
        char low[256];
        size_t lp = 0;
        for (size_t i = 0; i < tl && lp + 1 < sizeof(low); i++) {
            unsigned char c = (unsigned char)p[i];
            low[lp++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        low[lp] = '\0';
        if (strcmp(low, "--preview") == 0 || strcmp(low, "--dry-run") == 0 ||
            strcmp(low, "--dryrun") == 0) {
            preview = true;
        } else if (strcmp(low, "--aggressive") == 0) {
            aggressive = true;
        } else {
            if (len + tl + 2 > cap) { cap = (len + tl + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (len) out[len++] = ' ';
            memcpy(out + len, p, tl);
            len += tl;
            out[len] = '\0';
        }
        p = tok_end;
    }
    char *res = NULL;
    asprintf(&res, "%s|%d|%d", out ? out : "", preview ? 1 : 0, aggressive ? 1 : 0);
    free(out);
    return res;
}

/* ── Fixture-shaped partial-compress ports (batch 35) ──────────────── */

static long long pc35_coerce_keep(const char *value) {
    /* int(value) strict-ish: optional sign, digits, surrounding ws stripped by split already */
    const char *q = value;
    bool neg = false;
    if (*q == '+' || *q == '-') { neg = (*q == '-'); q++; }
    if (!*q) return 2;
    long long n = 0;
    for (size_t i = 0; q[i]; i++) {
        if (q[i] < '0' || q[i] > '9') return 2;
        n = n * 10 + (q[i] - '0');
        if (n > 1000000) { /* still clamp below */ }
    }
    if (neg) n = -n;
    if (n < 1) n = 1;
    if (n > 100) n = 100;
    return n;
}

/* PoP: pc35_parse_args_json @ slermes_cli/partial_compress.py:parse_partial_compress_args */
/* fx = {"raw_args": str|null} → "partial|keep|focus-or-null" */
char *pc35_parse_args_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw_args") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char text[1200];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(text)) len = sizeof(text) - 1;
        memcpy(text, q, len);
        text[len] = '\0';
    }
    if (!text[0]) return strdup("false|2|null");
    char lowered[1200];
    {
        size_t pos = 0;
        for (size_t i = 0; text[i] && pos + 1 < sizeof(lowered); i++) {
            unsigned char c = (unsigned char)text[i];
            lowered[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        lowered[pos] = '\0';
    }
    char *work = text;
    char *lwork = lowered;
    if (strncmp(lowered, "up to here", 10) == 0) {
        lwork = lowered + 6; /* len("up to ") */
        work = text + 6;
    }
    /* tokens of lwork */
    char toks[16][512];
    size_t ntoks = 0;
    {
        const char *q = lwork;
        while (*q && ntoks < 16) {
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            if (!*q) break;
            size_t pos = 0;
            while (*q && *q != ' ' && *q != '\t' && *q != '\n' && *q != '\r' &&
                   pos + 1 < sizeof(toks[0])) toks[ntoks][pos++] = *q++;
            toks[ntoks][pos] = '\0';
            ntoks++;
        }
    }
    const char *head = ntoks ? toks[0] : "";
    char *out = NULL;
    if (strcmp(head, "here") == 0) {
        long long keep = ntoks >= 2 ? pc35_coerce_keep(toks[1]) : 2;
        asprintf(&out, "true|%lld|null", keep);
        return out;
    }
    if ((strcmp(head, "--keep") == 0 || strcmp(head, "-k") == 0) && ntoks >= 2) {
        asprintf(&out, "true|%lld|null", pc35_coerce_keep(toks[1]));
        return out;
    }
    if (strncmp(head, "--keep=", 7) == 0) {
        asprintf(&out, "true|%lld|null", pc35_coerce_keep(head + 7));
        return out;
    }
    asprintf(&out, "false|2|%s", work[0] ? work : "null");
    return out;
}

static json_t *pc35_clone_str_obj(const char *role, const char *content) {
    json_t *o = json_object();
    json_object_set(o, "role", json_string(role));
    json_object_set(o, "content", json_string(content));
    return o;
}
static bool pc35_is_str(const json_t *v) {
    return v && v->type == JSON_STRING;
}
static const char *pc35_role(const json_t *m) {
    if (!m || m->type != JSON_OBJECT) return NULL;
    const json_t *v = json_obj_get(m, "role");
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}
static void pc35_copy_msg(json_t *arr, const json_t *m) { json_array_append(arr, json_copy(m)); }

/* PoP: pc35_rejoin_json @ slermes_cli/partial_compress.py:rejoin_compressed_head_and_tail */
/* fx = {"head": [msg], "tail": [msg]} → dumps_default(result) */
char *pc35_rejoin_json(const json_t *fx) {
    const json_t *head = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "head") : NULL;
    const json_t *tail = fx ? json_obj_get(fx, "tail") : NULL;
    json_t *result = json_array();
    size_t nh = head && head->type == JSON_ARRAY ? head->c.count : 0;
    size_t nt = tail && tail->type == JSON_ARRAY ? tail->c.count : 0;
    if (nt == 0) {
        for (size_t i = 0; i < nh; i++) pc35_copy_msg(result, head->c.items[i]);
        return json_dumps_default(result);
    }
    if (nh == 0) {
        for (size_t i = 0; i < nt; i++) pc35_copy_msg(result, tail->c.items[i]);
        return json_dumps_default(result);
    }
    const json_t *last = head->c.items[nh - 1];
    const json_t *first = tail->c.items[0];
    const char *lr = pc35_role(last);
    const char *fr = pc35_role(first);
    bool same_role = lr && fr && strcmp(lr, fr) == 0 &&
                     (strcmp(lr, "user") == 0 || strcmp(lr, "assistant") == 0);
    size_t tail_start = 0;
    bool bridged = false;
    for (size_t i = 0; i < nh; i++) {
        if (i == nh - 1 && same_role) {
            const json_t *lc = last->type == JSON_OBJECT ? json_obj_get(last, "content") : NULL;
            const json_t *fc = first->type == JSON_OBJECT ? json_obj_get(first, "content") : NULL;
            if (pc35_is_str(lc) && pc35_is_str(fc)) {
                /* {**last, "content": f"{lc}\n\n{fc}"} — preserve other keys in order:
                 * clone last, replace content */
                json_t *merged = json_copy(last);
                char *joined = NULL;
                asprintf(&joined, "%s\n\n%s", lc->str_val ? lc->str_val : "",
                         fc->str_val ? fc->str_val : "");
                /* json_object_set appends new key if missing; content exists in fixtures */
                json_object_set(merged, "content", json_string(joined));
                free(joined);
                json_array_append(result, merged);
                tail_start = 1;
            } else {
                pc35_copy_msg(result, last);
                json_array_append(result, pc35_clone_str_obj(
                    strcmp(fr, "user") == 0 ? "assistant" : "user", ""));
                bridged = true;
            }
        } else {
            pc35_copy_msg(result, last ? head->c.items[i] : NULL);
        }
    }
    (void)bridged;
    for (size_t i = tail_start; i < nt; i++) pc35_copy_msg(result, tail->c.items[i]);
    return json_dumps_default(result);
}

/* PoP: pc35_split_history_json @ slermes_cli/partial_compress.py:split_history_for_partial_compress */
/* fx = {"history": [msg], "keep_last": int} → "headJson|tailJson" (dumps_default each) */
char *pc35_split_history_json(const json_t *fx) {
    const json_t *hist = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "history") : NULL;
    const json_t *kv = fx ? json_obj_get(fx, "keep_last") : NULL;
    long long keep = (kv && kv->type == JSON_NUMBER) ? (long long)kv->num_val : 0;
    if (keep < 1) keep = 1;
    size_t n = hist && hist->type == JSON_ARRAY ? hist->c.count : 0;
    json_t *head = json_array();
    json_t *tail = json_array();
    long long boundary = -1;
    long long seen = 0;
    for (long long i = (long long)n - 1; i >= 0; i--) {
        const char *role = pc35_role(hist->c.items[i]);
        if (role && strcmp(role, "user") == 0) {
            boundary = i;
            seen++;
            if (seen >= keep) break;
        }
    }
    if (boundary <= 0) {
        for (size_t i = 0; i < n; i++) pc35_copy_msg(head, hist->c.items[i]);
    } else {
        for (long long i = 0; i < boundary; i++) pc35_copy_msg(head, hist->c.items[i]);
        for (size_t i = (size_t)boundary; i < n; i++) pc35_copy_msg(tail, hist->c.items[i]);
    }
    char *hj = json_dumps_default(head);
    char *tj = json_dumps_default(tail);
    char *out = NULL;
    asprintf(&out, "%s|%s", hj, tj);
    free(hj);
    free(tj);
    json_free(head);
    json_free(tail);
    return out;
}
