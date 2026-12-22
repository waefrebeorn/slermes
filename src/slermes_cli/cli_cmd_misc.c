/*
 * cli_cmd_misc.c — Misc slash-command handlers extracted from commands.c.
 * Self-contained command-category module.
 */

#include "libplugin/plugin.h"
#include "cli_cmd_misc.h"
#include "commands_shared.h"
#include <sys/stat.h>
#include "slermes_core_types.h"
#include "slermes_json.h"

/* src/port_missing_impl.c: manifests for plugins installed as Python entry points. They are not
 * .so files in the plugins directory, so the directory scan below can never see them. */
json_t *discover_entrypoint_manifests(void);

/* One line per entry-point plugin, matching the directory listing's shape. */
static void print_entrypoint_plugins(void)
{
    json_t *manifests = discover_entrypoint_manifests();
    if (!manifests) return;
    size_t n = json_len(manifests);
    if (n == 0) { json_free(manifests); return; }

    printf("Entry-point plugins:\n");
    for (size_t i = 0; i < n; i++) {
        const json_t *m = json_get(manifests, i);
        const char *name = json_get_str(m, "name", "?");
        const char *ver = json_get_str(m, "version", "");
        const char *desc = json_get_str(m, "description", "");
        const json_t *caps = json_obj_get(m, "capabilities");
        size_t ncaps = (caps && caps->type == JSON_ARRAY) ? json_len(caps) : 0;
        printf("  %s %s%s%s", name, ver[0] ? "v" : "", ver,
               ncaps ? " [" : "");
        for (size_t c = 0; c < ncaps; c++) {
            const json_t *cap = json_get(caps, c);
            printf("%s%s", c ? ", " : "", cap && cap->str_val ? cap->str_val : "?");
        }
        printf("%s%s\n", ncaps ? "]" : "",
               desc[0] ? "" : "");
        if (desc[0]) printf("      %s\n", desc);
    }
    json_free(manifests);
}

/* /plugins: List installed plugins and their status */
void cmd_plugins(const char *args, agent_state_t *state) {
    (void)state;
    /* Resolve plugins directory */
    char plugins_dir[SLERMES_PATH_MAX];
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof(home));
    snprintf(plugins_dir, sizeof(plugins_dir), "%s/plugins", home);

    /* Parse subcommand */
    char subcmd[64] = "", subarg[256] = "";
    if (args && args[0]) {
        if (sscanf(args, "%63s %255[^\n]", subcmd, subarg) < 1)
            snprintf(subcmd, sizeof(subcmd), "%s", args);
    }

    /* Default: list */
    if (!subcmd[0] || strcmp(subcmd, "list") == 0) {
        printf("Plugin system status:\n");
        printf("  Directory: %s\n", plugins_dir);

        DIR *d = opendir(plugins_dir);
        if (!d) {
            /* No directory is not "no plugins": entry-point plugins live in site-packages. */
            printf("  Directory not present\n");
            print_entrypoint_plugins();
            return;
        }

        int count = 0;
        struct dirent *entry;
        while ((entry = readdir(d)) != NULL) {
            if (!slermes_dirent_is_file(plugins_dir, entry->d_name)) continue;
            const char *dot = strrchr(entry->d_name, '.');
            if (!dot || strcmp(dot, ".so") != 0) continue;

            char full_path[SLERMES_PATH_MAX];
            snprintf(full_path, sizeof(full_path), "%s/%s", plugins_dir, entry->d_name);

            plugin_t *p = plugin_load(full_path);
            if (p) {
                const plugin_version_t *ver = plugin_version(p);
                char ver_buf[32];
                plugin_version_str(ver, ver_buf, sizeof(ver_buf));
                printf("  %s v%s (%s) — %s\n",
                       plugin_name(p), ver_buf,
                       plugin_type_str(plugin_type(p)),
                       plugin_description(p) ? plugin_description(p) : "no description");
                plugin_unload(p);
            } else {
                printf("  %s — (unloadable: %s)\n", entry->d_name, plugin_error());
            }
            count++;
        }
        closedir(d);
        printf("  Total plugins: %d\n", count);
        print_entrypoint_plugins();
        return;
    }

    /* show <name>: Show detailed info about a specific plugin */
    if (strcmp(subcmd, "show") == 0) {
        if (!subarg[0]) {
            printf("Usage: /plugins show <plugin_name>\n");
            return;
        }
        char full_path[SLERMES_PATH_MAX];
        snprintf(full_path, sizeof(full_path), "%s/%s.so", plugins_dir, subarg);

        plugin_t *p = plugin_load(full_path);
        if (!p) {
            /* Try without .so suffix */
            snprintf(full_path, sizeof(full_path), "%s/%s", plugins_dir, subarg);
            p = plugin_load(full_path);
        }
        if (!p) {
            printf("Plugin '%s' not found or unloadable: %s\n", subarg, plugin_error());
            return;
        }

        const plugin_version_t *ver = plugin_version(p);
        char ver_buf[32];
        plugin_version_str(ver, ver_buf, sizeof(ver_buf));
        printf("Name:        %s\n", plugin_name(p));
        printf("Version:     %s\n", ver_buf);
        printf("Type:        %s\n", plugin_type_str(plugin_type(p)));
        printf("Path:        %s\n", full_path);
        printf("Description: %s\n", plugin_description(p) ? plugin_description(p) : "(none)");
        /* Dependencies */
        int dep_count = 0;
        const plugin_dep_t *deps = plugin_deps(p, &dep_count);
        if (deps && dep_count > 0) {
            printf("Deps:        ");
            for (int di = 0; di < dep_count && di < PLUGIN_MAX_DEPS; di++) {
                if (di > 0) printf(", ");
                printf("%s", deps[di].name);
                if (deps[di].optional) printf(" (optional)");
            }
            printf("\n");
        } else {
            printf("Deps:        (none)\n");
        }
        plugin_unload(p);
        return;
    }

    /* install <path>: Copy a plugin .so into the plugins directory */
    if (strcmp(subcmd, "install") == 0) {
        if (!subarg[0]) {
            printf("Usage: /plugins install <source_path>\n");
            return;
        }

        /* Resolve destination filename from source path */
        const char *src_name = strrchr(subarg, '/');
        src_name = src_name ? src_name + 1 : subarg;

        /* Ensure .so extension */
        const char *dot = strrchr(src_name, '.');
        if (!dot || strcmp(dot, ".so") != 0) {
            printf("Error: plugin file must have .so extension\n");
            return;
        }

        /* Build destination path */
        char dest_path[SLERMES_PATH_MAX];
        snprintf(dest_path, sizeof(dest_path), "%s/%s", plugins_dir, src_name);

        /* Check if plugin already exists */
        struct stat st;
        if (stat(dest_path, &st) == 0) {
            printf("Error: plugin '%s' already exists at %s\n", src_name, dest_path);
            printf("  Use /plugins remove %s first to replace it\n", src_name);
            return;
        }

        /* Open source file */
        FILE *src_fp = fopen(subarg, "rb");
        if (!src_fp) {
            printf("Error: cannot open source '%s': %s\n", subarg, strerror(errno));
            return;
        }

        /* Create destination file */
        FILE *dst_fp = fopen(dest_path, "wb");
        if (!dst_fp) {
            printf("Error: cannot create '%s': %s\n", dest_path, strerror(errno));
            fclose(src_fp);
            return;
        }

        /* Copy contents */
        char copy_buf[8192];
        size_t nread;
        size_t total = 0;
        while ((nread = fread(copy_buf, 1, sizeof(copy_buf), src_fp)) > 0) {
            if (fwrite(copy_buf, 1, nread, dst_fp) != nread) {
                printf("Error: write error during copy\n");
                fclose(src_fp);
                fclose(dst_fp);
                unlink(dest_path);
                return;
            }
            total += nread;
        }
        fclose(src_fp);
        fclose(dst_fp);

        /* Verify: try to load the plugin */
        plugin_t *p = plugin_load(dest_path);
        if (p) {
            printf("Plugin '%s' installed successfully (%zu bytes)\n", src_name, total);
            printf("  Name:    %s\n", plugin_name(p));
            printf("  Version: %s\n", plugin_version_str(plugin_version(p),
                   (char[32]){0}, 32));
            printf("  Type:    %s\n", plugin_type_str(plugin_type(p)));
            plugin_unload(p);
        } else {
            printf("Warning: plugin '%s' copied but failed to load: %s\n",
                   src_name, plugin_error());
            printf("  The file is at %s\n", dest_path);
        }
        return;
    }

    /* remove <name>: Delete a plugin from the plugins directory */
    if (strcmp(subcmd, "remove") == 0) {
        if (!subarg[0]) {
            printf("Usage: /plugins remove <plugin_name>\n");
            return;
        }

        char full_path[SLERMES_PATH_MAX];
        snprintf(full_path, sizeof(full_path), "%s/%s.so", plugins_dir, subarg);

        struct stat st;
        if (stat(full_path, &st) != 0) {
            /* Try without .so suffix */
            snprintf(full_path, sizeof(full_path), "%s/%s", plugins_dir, subarg);
            if (stat(full_path, &st) != 0) {
                printf("Error: plugin '%s' not found in %s\n", subarg, plugins_dir);
                return;
            }
        }

        if (unlink(full_path) != 0) {
            printf("Error: cannot remove '%s': %s\n", full_path, strerror(errno));
            return;
        }

        printf("Plugin '%s' removed successfully\n", subarg);
        return;
    }

    /* Unknown subcommand */
    printf("Usage: /plugins [list|show <name>|install <path>|remove <name>]\n");
    printf("  list                List all installed plugins\n");
    printf("  show <name>         Show detailed information about a plugin\n");
    printf("  install <path>      Install a plugin .so file\n");
    printf("  remove <name>       Remove an installed plugin\n");
}

/* ============================================================
 *  cmd_python — run a Python slermes_cli/<module> via subprocess.
 *  Bridging primary target: the N/A modules documented in
 *  src/cli/cli_gaps.c (argparse, OAuth, pyperclip, Docker, portal,
 *  clipboard, gateway, kanban, inventory, nous_*, etc.) that are
 *  never reached from C. This is the live delegation path those
 *  50 modules were registered "slermes python <module>" for but
 *  which had no dispatcher (cli_subprocess_invoke was dead code).
 *
 *  Usage: /python <module> [args...]
 *  Module is validated to [A-Za-z0-9_.] (no path traversal), then:
 *     SLERMES_HOME/<python> -m slermes_cli.<module> [args...]
 *  falling back to bare `python -m slermes_cli.<module>`.
 * ============================================================ */
static bool cmd_python_module_name_valid(const char *m) {
    if (!m || !m[0]) return false;
    for (const char *p = m; *p; p++) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '_' || *p == '.'))
            return false;
    }
    return true;
}

/* Access(F_OK) check so we don't shell out to a nonexistent SLERMES_HOME/python. */
static bool command_python_usable(const char *py) {
    if (!py || !py[0]) return false;
    struct stat st;
    return stat(py, &st) == 0 || access(py, F_OK) == 0;
}

/* Locate the directory that CONTAINS slermes_cli/ (i.e. the the upstream
 * source root). On this box that is C:\Users\<u>\the upstream; on a real
 * install it is the agent payload root. Returns malloc'd path or NULL. */
static char *cmd_python_find_agent_root(void) {
    const char *home = getenv("SLERMES_HOME");
    char probe[1024];
    if (home && *home) {
        /* <home>/ is config dir; <home> may also sit next to an agent root */
        snprintf(probe, sizeof(probe), "%s/slermes_cli", home);
        if (access(probe, F_OK) == 0) {
            char *root = malloc(strlen(home) + 1);
            if (root) strcpy(root, home);
            return root;
        }
        snprintf(probe, sizeof(probe), "%s/../slermes-cli", home);
        if (access(probe, F_OK) == 0) {
            char *root = malloc(strlen(home) + 1 + 3);
            if (root) snprintf(root, strlen(home) + 1 + 3, "%s/..", home);
            return root;
        }
    }
    /* Same override the watercup twin runtime honors. */
    const char *quarry = getenv("SLERMES_QUARRY");
    if (quarry && *quarry) {
        snprintf(probe, sizeof(probe), "%s/slermes_cli", quarry);
        if (access(probe, F_OK) == 0) return strdup(quarry);
    }
    /* Dev-box layout derived from the user profile -- never a baked username. */
    {
        extern void slermes_user_home(char *, size_t);
        char uhome[1024];
        slermes_user_home(uhome, sizeof(uhome));
        if (uhome[0]) {
            snprintf(probe, sizeof(probe), "%s/slermes-agent/slermes_cli", uhome);
            if (access(probe, F_OK) == 0) {
                char *root = malloc(strlen(uhome) + sizeof("/slermes-agent"));
                if (root) snprintf(root, strlen(uhome) + sizeof("/slermes-agent"), "%s/slermes-agent", uhome);
                return root;
            }
        }
    }
    return NULL;
}

/* Prefer a real, spawnable interpreter. The WindowsApps payload python is
 * ACL-blocked for native child processes (Access denied in popen), so probe
 * candidates that the C binary may actually exec. Returns malloc'd path or NULL. */
static char *cmd_python_find_interpreter(void) {
    /* MSYS2 mingw python is a real exe and imports slermes_cli via PYTHONPATH. */
    static const char *real_cands[] = {
        "C:/msys64/mingw64/bin/python.exe",
        "C:/msys64/mingw64/bin/python3.exe",
        NULL
    };
    for (int i = 0; real_cands[i]; i++) {
        if (access(real_cands[i], F_OK) == 0) return strdup(real_cands[i]);
    }
    /* Fall back to PATH python; may fail with Access denied for the payload. */
    return strdup("python");
}

void cmd_python(const char *args, agent_state_t *state) {
    (void)state;
    if (!args || !args[0]) {
        printf("Usage: /python <module> [args...]\n");
        printf("  Run a Python slermes_cli submodule (slermes python <module>).\n");
        return;
    }
    char module[128];
    const char *sp = args;
    while (*sp == ' ') sp++;
    size_t n = 0;
    while (sp[n] && sp[n] != ' ' && n + 1 < sizeof(module)) n++;
    memcpy(module, sp, n);
    module[n] = '\0';
    if (!cmd_python_module_name_valid(module)) {
        printf("Invalid module name '%s'.\n", module);
        return;
    }
    const char *rest = sp + n;
    while (*rest == ' ') rest++;

    char *agent_root = cmd_python_find_agent_root();
    char *py = cmd_python_find_interpreter();
    /* Inject PYTHONPATH into the child's environment so `python -m slermes_cli.X`
     * resolves the live source. do NOT prefix the command line with batch
     * (`set X=Y&& ...`) — that construct hangs cmd.exe under popen. */
    if (agent_root && *agent_root) {
        setenv("PYTHONPATH", agent_root, 1);
    }
    char cmd[4096];
    int w = 0;
    if (py) {
        char q[1024];
        snprintf(q, sizeof(q), "\"%s\"", py);
        w = snprintf(cmd, sizeof(cmd), "%s", q);
        free(py);
    } else {
        w = snprintf(cmd, sizeof(cmd), "python");
    }
    if (agent_root) free(agent_root);
    int tail = snprintf(cmd + (w < 0 ? 0 : w), sizeof(cmd) - (size_t)(w < 0 ? 0 : w),
                        " -m slermes_cli.%s %s 2>&1", module, rest);
    if (tail < 0) return;
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        printf("Failed to start python for module '%s'.\n", module);
        return;
    }
    char buf[512];
    size_t got;
    while ((got = fread(buf, 1, sizeof(buf), fp)) > 0)
        fwrite(buf, 1, got, stdout);
    int rc = pclose(fp);
    printf("\n[python %s exited %d]\n", module, rc);
}


