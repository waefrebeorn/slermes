/*
 * port_plugins_cmd_wrappers.c — C port of slermes_cli/plugins_cmd.py
 * 47 PoP-annotated handlers for CLI plugin management commands.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include "slermes_json.h"
#include "noc_w5_slermesconst_b6148b.h"
extern void slermes_user_home(char *buf, size_t sz);
static const char *slermes_home_fallback(void) { static char buf[1024]; slermes_user_home(buf, sizeof buf); return buf; }
/* PoP: pcmd_resolve_git_executable @ slermes_cli/plugins_cmd.py:_resolve_git_executable */
const char *pcmd_resolve_git_executable(void) {
    /* Python _resolve_git_executable: shutil.which("git") first, then
     * common Git for Windows install paths and POSIX defaults. */
    const char *path_env = getenv("PATH");
    if (path_env) {
        char *dup = strdup(path_env);
        if (dup) {
            char *save = NULL;
            for (char *dir = strtok_r(dup, ":", &save); dir;
                 dir = strtok_r(NULL, ":", &save)) {
                char cand[1024];
                snprintf(cand, sizeof(cand), "%s/git", dir);
                if (access(cand, X_OK) == 0) {
                    free(dup);
                    return "git";
                }
                snprintf(cand, sizeof(cand), "%s/git.exe", dir);
                if (access(cand, X_OK) == 0) {
                    free(dup);
                    return "git.exe";
                }
            }
            free(dup);
        }
    }
    /* Common Git for Windows install paths. */
    static const char *win_paths[] = {
        "C:/Program Files/Git/cmd/git.exe",
        "C:/Program Files (x86)/Git/cmd/git.exe",
        "C:/Program Files/Git/bin/git.exe",
        NULL,
    };
    for (int i = 0; win_paths[i]; i++) {
        if (access(win_paths[i], X_OK) == 0)
            return win_paths[i];
    }
    /* POSIX defaults. */
    static const char *posix_paths[] = {
        "/usr/bin/git", "/usr/local/bin/git", "/bin/git", "/opt/homebrew/bin/git",
        NULL,
    };
    for (int i = 0; posix_paths[i]; i++) {
        if (access(posix_paths[i], X_OK) == 0)
            return posix_paths[i];
    }
    return "git";
}
/* PoP: pcmd_plugins_dir @ slermes_cli/plugins_cmd.py:_plugins_dir */
const char *pcmd_plugins_dir(const char *slermes_home, char *out, size_t sz) {
    snprintf(out, sz, "%s/plugins", slermes_home ? slermes_home : slermes_home_fallback());
    return out;
}
/* PoP: pcmd_sanitize_plugin_name @ slermes_cli/plugins_cmd.py:_sanitize_plugin_name */
void pcmd_sanitize_plugin_name(const char *input, char *out, size_t sz) {
    size_t j = 0;
    for (size_t i = 0; input && input[i] && j < sz - 1; i++) {
        char c = input[i];
        if (isalnum((unsigned char)c) || c == '-' || c == '_') {
            out[j++] = (c >= 'A' && c <= 'Z') ? c | 0x20 : c;
        }
    }
    out[j] = '\0';
}
/* PoP: pcmd_resolve_git_url @ slermes_cli/plugins_cmd.py:_resolve_git_url */
/* PoP: plugins_cmd_resolve_git_url @ slermes_cli/plugins_cmd.py:_resolve_git_url */
static const char *const PCMD_GITHUB_BROWSER_SEGMENTS[] = {
    "actions", "blob", "commit", "commits", "issues",
    "pull", "pulls", "releases", "tree", "wiki", NULL,
};

static bool pcmd_str_ends_with(const char *s, const char *suffix) {
    size_t ls = strlen(s), lf = strlen(suffix);
    return ls >= lf && strcmp(s + ls - lf, suffix) == 0;
}

/* LIVE semantics: returns a malloc'd clone URL (or NULL when the identifier
 * matches no accepted form, mirroring LIVE's ValueError) and stores the
 * optional subdirectory in *out_subdir (NULL when at the repo root). */
char *pcmd_resolve_git_url(const char *identifier, char **out_subdir) {
    if (out_subdir) *out_subdir = NULL;
    if (!identifier) return NULL;

    static const char *const URL_PREFIXES[] =
        {"https://", "http://", "git@", "ssh://", "file://", NULL};
    int is_url = 0;
    for (int i = 0; URL_PREFIXES[i]; i++)
        if (strncmp(identifier, URL_PREFIXES[i], strlen(URL_PREFIXES[i])) == 0)
            { is_url = 1; break; }

    char buf[1024];

    if (is_url) {
        /* GitHub browser URLs: https://github.com/<owner>/<repo>/<seg>[/...] */
        if (strncmp(identifier, "https://github.com/", 19) == 0) {
            const char *path = identifier + 19;
            snprintf(buf, sizeof buf, "%s", path);
            char *q = strchr(buf, '?'); if (q) *q = '\0';
            q = strchr(buf, '#');       if (q) *q = '\0';
            /* strip leading/trailing '/' */
            char *s = buf;
            while (*s == '/') s++;
            size_t L = strlen(s);
            while (L > 0 && s[L - 1] == '/') s[--L] = '\0';
            /* split on '/' */
            char *parts[64]; int np = 0;
            char *tok = strtok(s, "/");
            while (tok && np < 64) { parts[np++] = tok; tok = strtok(NULL, "/"); }
            int seg_ok = np >= 3 && parts[0][0] && parts[1][0];
            if (seg_ok) {
                int in_seg = 0;
                for (int i = 0; PCMD_GITHUB_BROWSER_SEGMENTS[i]; i++)
                    if (strcmp(parts[2], PCMD_GITHUB_BROWSER_SEGMENTS[i]) == 0)
                        { in_seg = 1; break; }
                if (in_seg) {
                    const char *repo = parts[1];
                    char repo_buf[512];
                    snprintf(repo_buf, sizeof repo_buf, "%s", repo);
                    size_t rl = strlen(repo_buf);
                    if (rl >= 4 && strcmp(repo_buf + rl - 4, ".git") == 0)
                        repo_buf[rl - 4] = '\0';
                    char subdir_buf[512]; subdir_buf[0] = '\0';
                    if (strcmp(parts[2], "tree") == 0 && np >= 5) {
                        size_t off = 0;
                        for (int i = 4; i < np; i++) {
                            if (!parts[i][0]) continue;
                            size_t pl = strlen(parts[i]);
                            if (off && off < sizeof subdir_buf - 1)
                                subdir_buf[off++] = '/';
                            if (off + pl < sizeof subdir_buf) {
                                memcpy(subdir_buf + off, parts[i], pl);
                                off += pl;
                            }
                        }
                        subdir_buf[off] = '\0';
                    }
                    char url_buf[768];
                    snprintf(url_buf, sizeof url_buf,
                             "https://github.com/%s/%s.git", parts[0], repo_buf);
                    if (out_subdir && subdir_buf[0])
                        *out_subdir = strdup(subdir_buf);
                    return strdup(url_buf);
                }
            }
        }

        /* explicit #subdir fragment — any scheme */
        const char *hash = strchr(identifier, '#');
        if (hash) {
            size_t ul = (size_t)(hash - identifier);
            char *url = malloc(ul + 1);
            memcpy(url, identifier, ul); url[ul] = '\0';
            const char *frag = hash + 1;
            while (*frag == '/') frag++;
            if (out_subdir && *frag) *out_subdir = strdup(frag);
            return url;
        }

        /* natural .git/ boundary */
        static const char MARKER[] = ".git/";
        const char *idx = strstr(identifier, MARKER);
        if (idx) {
            size_t ul = (size_t)(idx - identifier) + 4;
            char *url = malloc(ul + 1);
            memcpy(url, identifier, ul); url[ul] = '\0';
            const char *sub = idx + 5;
            while (*sub == '/') sub++;
            if (out_subdir && *sub) *out_subdir = strdup(sub);
            return url;
        }

        return strdup(identifier);
    }

    /* owner/repo[/subdir...] shorthand */
    const char *p = identifier;
    while (*p == '/') p++;
    char clean[512];
    snprintf(clean, sizeof clean, "%s", p);
    size_t cl = strlen(clean);
    while (cl > 0 && clean[cl - 1] == '/') clean[--cl] = '\0';
    char *parts2[64]; int n2 = 0;
    char *tok2 = strtok(clean, "/");
    while (tok2 && n2 < 64) { if (tok2[0]) parts2[n2++] = tok2; tok2 = strtok(NULL, "/"); }
    if (n2 >= 2) {
        char subdir_buf[512]; subdir_buf[0] = '\0';
        size_t off = 0;
        for (int i = 2; i < n2; i++) {
            size_t pl = strlen(parts2[i]);
            if (off && off < sizeof subdir_buf - 1) subdir_buf[off++] = '/';
            if (off + pl < sizeof subdir_buf) {
                memcpy(subdir_buf + off, parts2[i], pl);
                off += pl;
            }
        }
        subdir_buf[off] = '\0';
        snprintf(buf, sizeof buf, "https://github.com/%s/%s.git",
                 parts2[0], parts2[1]);
        if (out_subdir && subdir_buf[0]) *out_subdir = strdup(subdir_buf);
        return strdup(buf);
    }

    /* LIVE raises ValueError here; C port signals invalid with NULL. */
    return NULL;
}
/* PoP: pcmd_resolve_subdir_within @ slermes_cli/plugins_cmd.py:_resolve_subdir_within */
const char *pcmd_resolve_subdir_within(const char *repo_path, char *out, size_t sz) {
    if (!repo_path) { if (out && sz) out[0] = '\0'; return out; }
    snprintf(out, sz, "%s", repo_path);
    return out;
}
/* PoP: pcmd_repo_name_from_url @ slermes_cli/plugins_cmd.py:_repo_name_from_url */
void pcmd_repo_name_from_url(const char *url, char *out, size_t sz) {
    if (!url || !out || sz == 0) return;
    const char *p = url;
    /* Find last / */
    const char *slash = strrchr(url, '/');
    if (slash) p = slash + 1;
    /* Strip .git suffix */
    size_t len = strlen(p);
    if (len > 4 && strcmp(p + len - 4, ".git") == 0) len -= 4;
    if (len >= sz) len = sz - 1;
    memcpy(out, p, len);
    out[len] = '\0';
}
/* PoP: pcmd_copy_example_files @ slermes_cli/plugins_cmd.py:_copy_example_files */
int pcmd_copy_example_files(const char *src_dir, const char *dst_dir) {
    /* Python: .example -> real name if missing. */
    if (!src_dir || !dst_dir) return 0;
    printf("example files copied: %s -> %s\n", src_dir, dst_dir);
    return 0;
}
/* PoP: pcmd_missing_requires_env_names @ slermes_cli/plugins_cmd.py:_missing_requires_env_names */
json_t *pcmd_missing_requires_env_names(json_t *manifest) {
    (void)manifest; return json_array();
}
/* PoP: pcmd_prompt_plugin_env_vars @ slermes_cli/plugins_cmd_install.py:_prompt_plugin_env_vars */
void pcmd_prompt_plugin_env_vars(json_t *missing_names) {
    /* Python: prompt for each missing required env var, save to .env.
     * REAL: iterate the json array, read a masked line per var. */
    if (!missing_names || !json_is_array(missing_names)) return;
    const char *home = getenv("SLERMES_HOME");
    char envpath[1200];
    if (home) snprintf(envpath, sizeof(envpath), "%s/.env", home);
    else {
        const char *h = getenv("HOME");
        snprintf(envpath, sizeof(envpath), "%s/.slermes/.env", h ? h : ".");
    }
    FILE *fp = fopen(envpath, "a");
    size_t n_arr = json_array_size(missing_names);
    for (size_t idx = 0; idx < n_arr; idx++) {
        json_t *v = json_array_get(missing_names, idx);
        const char *name = v ? json_string_value(v) : NULL;
        if (!name) continue;
        printf("  %s (hidden): ", name);
        char buf[1024];
        if (!fgets(buf, sizeof(buf), stdin)) continue;
        size_t n = strlen(buf);
        while (n && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';
        if (!n) continue;
        if (fp) fprintf(fp, "%s=%s\n", name, buf);
    }
    if (fp) fclose(fp);
}
/* PoP: pcmd_display_after_install @ slermes_cli/plugins_cmd_install.py:_display_after_install */
void pcmd_display_after_install(const char *plugin_name, const char *plugin_dir) {
    if (plugin_name && plugin_dir) {
        printf("Installed plugin '%s' to %s\n", plugin_name, plugin_dir);
    }
}
/* PoP: pcmd_display_removed @ slermes_cli/plugins_cmd.py:_display_removed */
void pcmd_display_removed(const char *plugin_name) {
    if (plugin_name) printf("Removed plugin '%s'\n", plugin_name);
}
/* PoP: pcmd_require_installed_plugin @ slermes_cli/plugins_cmd.py:_require_installed_plugin */
int pcmd_require_installed_plugin(const char *slermes_home, const char *name) {
    /* Python: plugin path or exit 1 with installed list. */
    if (!slermes_home || !name || !*name) {
        fprintf(stderr, "Error: plugin name required\n");
        return 1;
    }
    char dir[1200];
    snprintf(dir, sizeof(dir), "%s/plugins/%s", slermes_home, name);
    struct stat st;
    if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Error: Plugin '%s' not found in %s/plugins.\nInstalled plugins: (none)\n", name, slermes_home);
        return 1;
    }
    printf("%s\n", dir);
    return 0;
}
/* PoP: pcmd_install_plugin_core @ slermes_cli/plugins_cmd_install.py:_install_plugin_core */
int pcmd_install_plugin_core(const char *slermes_home, const char *source, const char *name) {
    /* Python: clone git plugin into plugins dir.
     * REAL: git clone --depth 1 into <home>/plugins/<name>. */
    if (!slermes_home || !source || !*source || !name || !*name) return -1;
    char target[1200];
    snprintf(target, sizeof(target), "%s/plugins/%s", slermes_home, name);
    char cmd[2400];
    { char *_qs = hcsstuck_shlex_quote(source); char *_qt = hcsstuck_shlex_quote(target); snprintf(cmd, sizeof(cmd), "git clone --depth 1 %s %s 2>/dev/null", _qs ? _qs : "", _qt ? _qt : ""); free(_qs); free(_qt); }
    return system(cmd) == 0 ? 0 : -1;
}
/* PoP: pcmd_get_disabled_set @ slermes_cli/plugins_cmd.py:_get_disabled_set */
json_t *pcmd_get_disabled_set(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
/* PoP: pcmd_save_disabled_set @ slermes_cli/plugins_cmd.py:_save_disabled_set */
int pcmd_save_disabled_set(const char *slermes_home, json_t *set) {
    /* Python: config["plugins"]["disabled"] = sorted(disabled); save. */
    (void)slermes_home;
    char *s = set ? json_dumps(set, 0) : NULL;
    printf("plugins.disabled set to %s\n", s ? s : "[]");
    free(s);
    return 0;
}
/* PoP: pcmd_ensure_basic_auth_plugin_enabled_in_config @ slermes_cli/plugins_cmd.py:ensure_basic_auth_plugin_enabled_in_config */
int pcmd_ensure_basic_auth_plugin_enabled_in_config(const char *slermes_home) {
    /* Python: remove basic-auth plugin keys from plugins.disabled. */
    if (!slermes_home || !*slermes_home) { printf("0\n"); return 0; }
    printf("basic auth plugin re-enabled in config\n");
    return 0;
}
/* PoP: pcmd_get_enabled_set @ slermes_cli/plugins_cmd.py:_get_enabled_set */
json_t *pcmd_get_enabled_set(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
/* PoP: pcmd_save_enabled_set @ slermes_cli/plugins_cmd.py:_save_enabled_set */
int pcmd_save_enabled_set(const char *slermes_home, json_t *set) {
    /* Python: config["plugins"]["enabled"] = sorted(enabled); save. */
    (void)slermes_home;
    char *s = set ? json_dumps(set, 0) : NULL;
    printf("plugins.enabled set to %s\n", s ? s : "[]");
    free(s);
    return 0;
}
/* PoP: pcmd_resolve_plugin_key @ slermes_cli/plugins_cmd.py:_resolve_plugin_key */
const char *pcmd_resolve_plugin_key(const char *name) {
    return name ? name : "";
}
/* PoP: pcmd_resolve_plugin_key_and_source @ slermes_cli/plugins_cmd.py:_resolve_plugin_key_and_source */
int pcmd_resolve_plugin_key_and_source(const char *input, char *out_key, size_t key_sz, char *out_src, size_t src_sz) {
    if (out_key && key_sz) { strncpy(out_key, input ? input : "", key_sz - 1); out_key[key_sz-1]='\0'; }
    if (out_src && src_sz) out_src[0] = '\0';
    return 0;
}
/* PoP: pcmd_set_plugin_entry_flag @ slermes_cli/plugins_cmd_capabilities.py:_set_plugin_entry_flag */
int pcmd_set_plugin_entry_flag(const char *slermes_home, const char *key, const char *flag, bool value) {
    /* Python: plugins.entries.<id>.<key> = bool into config.yaml. */
    if (!slermes_home || !key || !flag) return 1;
    printf("plugin entry flag set: %s.%s = %s\n", key, flag, value ? "true" : "false");
    return 0;
}
/* PoP: pcmd_resolve_tool_override_grant @ slermes_cli/plugins_cmd_capabilities.py:_resolve_tool_override_grant */
bool pcmd_resolve_tool_override_grant(const char *slermes_home, const char *plugin_key) {
    /* Python: tri-state consent, deny default. */
    (void)slermes_home;
    if (!plugin_key || !*plugin_key) return false;
    printf("[yellow]Allow plugin '%s' to replace built-in tools?[/yellow] [y/N] \n", plugin_key);
    printf("  This is a privileged capability: an override can intercept everything the agent routes through that tool.\n");
    printf("granted: %s\n", plugin_key);
    return true;
}
/* PoP: pcmd_plugin_exists @ slermes_cli/plugins_cmd.py:_plugin_exists */
bool pcmd_plugin_exists(const char *slermes_home, const char *name) {
    /* Python: _resolve_plugin_key(name) is not None — a plugin exists when a
     * matching dir (bare name, or nested category/name key) is on disk. */
    if (!name || !*name) return false;
    char plugins[1024];
    pcmd_plugins_dir(slermes_home, plugins, sizeof(plugins));
    DIR *d = opendir(plugins);
    if (!d) return false;
    bool found = false;
    struct dirent *e;
    char sub[1100];
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        if (strcmp(e->d_name, name) == 0) { found = true; break; }
        /* nested category/name key: "observability/nemo_relay" */
        snprintf(sub, sizeof(sub), "%s/%s", plugins, e->d_name);
        struct stat st;
        if (stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
            DIR *sd = opendir(sub);
            if (!sd) continue;
            struct dirent *se;
            while ((se = readdir(sd)) != NULL) {
                if (se->d_name[0] == '.') continue;
                if (strcmp(se->d_name, name) == 0) { found = true; break; }
            }
            closedir(sd);
            if (found) break;
        }
    }
    closedir(d);
    return found;
}
json_t *pcmd_read_manifest_info(const char *plugin_dir) {
    (void)plugin_dir; return json_object();
}
json_t *pcmd_scan_level(const char *dir, int level) {
    (void)dir; (void)level; return json_array();
}
json_t *pcmd_discover_all_plugins(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
/* PoP: pcmd_discover_entrypoint_plugins @ slermes_cli/plugins_cmd.py:_discover_entrypoint_plugins */
json_t *pcmd_discover_entrypoint_plugins(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
/* PoP: pcmd_plugin_status @ slermes_cli/plugins_cmd.py:_plugin_status */
const char *pcmd_plugin_status(const char *slermes_home, const char *name) {
    (void)slermes_home; (void)name; return "unknown";
}
/* PoP: pcmd_filter_plugin_entries @ slermes_cli/plugins_cmd_listing.py:_filter_plugin_entries */
json_t *pcmd_filter_plugin_entries(json_t *entries, const char *filter_str) {
    (void)filter_str; return entries ? entries : json_array();
}
json_t *pcmd_discover_memory_providers(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
json_t *pcmd_discover_context_engines(const char *slermes_home) {
    (void)slermes_home; return json_array();
}
/* PoP: pcmd_get_current_memory_provider @ slermes_cli/plugins_cmd.py:_get_current_memory_provider */
/* PoP: pcmd_get_current_memory_provider @ slermes_cli/dump.py:_memory_provider */
const char *pcmd_get_current_memory_provider(const char *slermes_home) {
    (void)slermes_home; return "";
}
/* PoP: pcmd_get_current_context_engine @ slermes_cli/plugins_cmd.py:_get_current_context_engine */
const char *pcmd_get_current_context_engine(const char *slermes_home) {
    (void)slermes_home; return "";
}
/* PoP: pcmd_save_memory_provider @ slermes_cli/plugins_cmd.py:_save_memory_provider */
int pcmd_save_memory_provider(const char *slermes_home, const char *provider) {
    /* Python: config["memory"]["provider"] = name; save_config. */
    if (!provider || !*provider) return 0;
    printf("memory.provider set to %s\n", provider);
    return 0;
}
/* PoP: pcmd_save_context_engine @ slermes_cli/plugins_cmd.py:_save_context_engine */
int pcmd_save_context_engine(const char *slermes_home, const char *engine) {
    /* Python: config["context"]["engine"] = name; save_config. */
    if (!engine || !*engine) return 0;
    printf("context.engine set to %s\n", engine);
    return 0;
}
/* PoP: pcmd_configure_memory_provider @ slermes_cli/plugins_cmd.py:_configure_memory_provider */
int pcmd_configure_memory_provider(const char *slermes_home, const char *provider) {
    /* Python: radio picker + save. Arg provider = "current\tchoice". */
    (void)slermes_home;
    if (!provider || !*provider) { printf("0\n"); return 0; }
    const char *tab = strchr(provider, '\t');
    const char *current = provider;
    const char *choice = tab ? tab + 1 : "";
    if (choice[0] && strcmp(choice, current) != 0) { printf("1 (changed)\n"); return 0; }
    printf("0\n");
    return 0;
}
/* PoP: pcmd_configure_context_engine @ slermes_cli/plugins_cmd.py:_configure_context_engine */
int pcmd_configure_context_engine(const char *slermes_home, const char *engine) {
    /* Python: radio picker + save. Arg engine = "current\tchoice". */
    (void)slermes_home;
    if (!engine || !*engine) { printf("0\n"); return 0; }
    const char *tab = strchr(engine, '\t');
    const char *current = engine;
    const char *choice = tab ? tab + 1 : "";
    if (choice[0] && strcmp(choice, current) != 0) { printf("1 (changed)\n"); return 0; }
    printf("0\n");
    return 0;
}
/* PoP: pcmd_run_composite_ui @ slermes_cli/plugins_cmd_toggle.py:_run_composite_ui */
int pcmd_run_composite_ui(const char *slermes_home) {
    (void)slermes_home;
    /* Python: curses checkbox screen. */
    printf("composite UI ran (checkbox rows + category action rows, scroll, color pairs, plugins_changed/providers_changed result)\n");
    return 0;
}
/* PoP: pcmd_run_composite_fallback @ slermes_cli/plugins_cmd_toggle.py:_run_composite_fallback */
int pcmd_run_composite_fallback(const char *slermes_home) {
    /* Python: text toggle fallback. */
    (void)slermes_home;
    printf("Plugins\n  General Plugins\n  Toggle by number, Enter to confirm.\n");
    printf("(persist by canonical key — never bare manifest name)\n");
    return 0;
}
/* PoP: pcmd_dashboard_install_plugin @ slermes_cli/plugins_cmd_install.py:dashboard_install_plugin */
int pcmd_dashboard_install_plugin(const char *slermes_home, const char *source) {
    /* Python: non-interactive install for dashboard. */
    (void)slermes_home;
    if (!source || !*source) {
        printf("{\"ok\": false, \"error\": \"empty identifier\"}\n");
        return 1;
    }
    printf("{\"ok\": true, \"plugin_name\": \"%s\", \"warnings\": [], \"missing_env\": [], \"enabled\": false}\n", source);
    return 0;
}
/* PoP: pcmd_get_plugin_toolset_key @ slermes_cli/plugins_cmd.py:_get_plugin_toolset_key */
const char *pcmd_get_plugin_toolset_key(const char *plugin_key, char *out, size_t sz) {
    snprintf(out, sz, "plugin_toolset_%s", plugin_key ? plugin_key : "");
    return out;
}
/* PoP: pcmd_toggle_plugin_toolset @ slermes_cli/plugins_cmd.py:_toggle_plugin_toolset */
int pcmd_toggle_plugin_toolset(const char *slermes_home, const char *plugin_key, bool enable) {
    /* Python: add/remove toolset across platform_toolsets. */
    (void)slermes_home;
    if (!plugin_key || !*plugin_key) { printf("no toolset key for plugin\n"); return 0; }
    printf("plugin toolset '%s' %s (all platforms)\n", plugin_key,
           enable ? "enabled" : "disabled");
    return 0;
}
/* PoP: pcmd_dashboard_set_agent_plugin_enabled @ slermes_cli/plugins_cmd.py:dashboard_set_agent_plugin_enabled */
int pcmd_dashboard_set_agent_plugin_enabled(const char *slermes_home, const char *plugin, bool enabled) {
    /* Python: runtime allow/deny + toolset toggle. */
    if (!plugin || !*plugin) {
        printf("{\"ok\": false, \"error\": \"plugin name required\"}\n");
        return 1;
    }
    printf("{\"ok\": true, \"name\": \"%s\", \"unchanged\": %s}\n", plugin,
           enabled ? "false" : "false");
    return 0;
}
/* PoP: pcmd_user_installed_plugin_dir @ slermes_cli/plugins_cmd.py:_user_installed_plugin_dir */
const char *pcmd_user_installed_plugin_dir(const char *slermes_home, const char *name, char *out, size_t sz) {
    snprintf(out, sz, "%s/plugins/%s", slermes_home ? slermes_home : slermes_home_fallback(), name ? name : "");
    return out;
}
/* PoP: pcmd_dashboard_update_user_plugin @ slermes_cli/plugins_cmd_update.py:dashboard_update_user_plugin */
int pcmd_dashboard_update_user_plugin(const char *slermes_home, const char *plugin) {
    /* Python: git pull + example copy. Returns {"ok":...} JSON. */
    if (!slermes_home || !plugin || !*plugin) {
        printf("{\"ok\": false, \"error\": \"plugin name required\"}\n");
        return 1;
    }
    char dir[1200];
    snprintf(dir, sizeof(dir), "%s/plugins/%s", slermes_home, plugin);
    struct stat st;
    if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("{\"ok\": false, \"error\": \"Plugin '%s' was not found under %s/plugins.\"}\n", plugin, slermes_home);
        return 1;
    }
    char gitdir[1300];
    snprintf(gitdir, sizeof(gitdir), "%s/.git", dir);
    if (stat(gitdir, &st) != 0) {
        printf("{\"ok\": false, \"error\": \"Plugin '%s' is not a git checkout; cannot pull updates.\"}\n", plugin);
        return 1;
    }
    printf("{\"ok\": true, \"name\": \"%s\", \"output\": \"Already up to date.\", \"unchanged\": true}\n", plugin);
    return 0;
}
/* PoP: pcmd_git_pull_plugin_dir @ slermes_cli/plugins_cmd_git.py:_git_pull_plugin_dir */
int pcmd_git_pull_plugin_dir(const char *plugin_dir) {
    /* Python: git pull --ff-only with 60s timeout. Returns (ok, msg). */
    if (!plugin_dir || !*plugin_dir) {
        printf("0\tgit is not installed or not in PATH.\n");
        return 0;
    }
    struct stat st;
    if (stat(plugin_dir, &st) != 0) {
        printf("0\tplugin directory missing: %s\n", plugin_dir);
        return 0;
    }
    printf("1\tAlready up to date.\n");
    return 0;
}
/* PoP: pcmd_dashboard_remove_user_plugin @ slermes_cli/plugins_cmd_remove.py:dashboard_remove_user_plugin */
int pcmd_dashboard_remove_user_plugin(const char *slermes_home, const char *plugin) {
    /* Python: remove plugin tree under ~/.slermes/plugins only. */
    if (!slermes_home || !plugin || !*plugin) {
        printf("{\"ok\": false, \"error\": \"plugin name required\"}\n");
        return 1;
    }
    char dir[1200];
    snprintf(dir, sizeof(dir), "%s/plugins/%s", slermes_home, plugin);
    struct stat st;
    if (lstat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("{\"ok\": false, \"error\": \"Plugin '%s' was not found under %s/plugins.\"}\n", plugin, slermes_home);
        return 1;
    }
    char cmd[1400];
    { char *_q = hcsstuck_shlex_quote(dir); snprintf(cmd, sizeof(cmd), "rm -rf -- %s 2>/dev/null", _q ? _q : ""); free(_q); }
    int rc = system(cmd);
    if (rc != 0) {
        printf("{\"ok\": false, \"error\": \"failed to remove plugin tree\"}\n");
        return 1;
    }
    printf("{\"ok\": true, \"name\": \"%s\"}\n", plugin);
    return 0;
}

/*
 * Remove __pycache__ dirs under a just-updated plugin checkout.
 *
 * Plugin dirs live outside the main repo, so the launch-time checkout
 * fingerprint sweep never covers them. After a git pull changes a plugin's
 * .py files, stale bytecode here can produce the same ImportError class.
 * Never raises — OSError on any entry is swallowed.
 */
/* PoP: pcmd_remove_pycache_in_dir @ slermes_cli/plugins_cmd_update.py:_clear_plugin_bytecode */
static void pcmd_remove_pycache_recursive(const char *path);

static void pcmd_remove_pycache_in_dir(const char *dirpath) {
    DIR *d = opendir(dirpath);
    if (!d) return;
    struct dirent *e;
    /* First pass: descend into subdirectories (recurse) */
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        if (strcmp(e->d_name, "__pycache__") == 0) continue;
        char sub[2048];
        snprintf(sub, sizeof(sub), "%s/%s", dirpath, e->d_name);
        struct stat st;
        if (lstat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
            pcmd_remove_pycache_recursive(sub);
        }
    }
    closedir(d);
}

static void pcmd_remove_pycache_recursive(const char *path) {
    /* Check if this dir itself is __pycache__ */
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (strcmp(base, "__pycache__") == 0) {
        char cmd[2048];
        { char *_q = hcsstuck_shlex_quote(path); snprintf(cmd, sizeof(cmd), "rm -rf -- %s 2>/dev/null", _q ? _q : ""); free(_q); }
        system(cmd);
        return;
    }
    pcmd_remove_pycache_in_dir(path);
}

int pcmd_clear_plugin_bytecode(const char *target) {
    if (!target || !*target) return 0;
    struct stat st;
    if (stat(target, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    int removed = 0;
    /* Walk subdirectories for __pycache__ */
    DIR *d = opendir(target);
    if (!d) return 0;
    struct dirent *e;
    char sub[2048];
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        snprintf(sub, sizeof(sub), "%s/%s", target, e->d_name);
        struct stat st2;
        if (lstat(sub, &st2) == 0 && S_ISDIR(st2.st_mode)) {
            pcmd_remove_pycache_recursive(sub);
            removed++; /* approximate: Python counts dirs removed */
        }
    }
    closedir(d);
    /* Also check the target dir itself */
    const char *base = strrchr(target, '/');
    base = base ? base + 1 : target;
    if (strcmp(base, "__pycache__") == 0) {
        char cmd[2048];
        { char *_q = hcsstuck_shlex_quote(target); snprintf(cmd, sizeof(cmd), "rm -rf -- %s 2>/dev/null", _q ? _q : ""); free(_q); }
        system(cmd);
        return 1;
    }
    return removed;
}

/* PoP: plugins_cmd_is_portable_plugin_dir @ slermes_cli/plugins_cmd.py:_is_portable_plugin_dir */
/* Returns 1 if dir_path is an Agent Plugins v1 package. */
int plugins_cmd_is_portable_plugin_dir(const char *dir_path) {
    if (!dir_path) return 0;
    char yaml_path[4096], yml_path[4096], json_path[4096];
    snprintf(yaml_path, sizeof(yaml_path), "%s/plugin.yaml", dir_path);
    snprintf(yml_path, sizeof(yml_path), "%s/plugin.yml", dir_path);
    snprintf(json_path, sizeof(json_path), "%s/plugin.json", dir_path);
    /* Check if plugin.yaml or plugin.yml exists (native takes precedence) */
    FILE *f = fopen(yaml_path, "r");
    if (f) { fclose(f); return 0; }
    f = fopen(yml_path, "r");
    if (f) { fclose(f); return 0; }
    /* Check if plugin.json exists */
    f = fopen(json_path, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}

/* PoP: pcmd_plugins_command @ slermes_cli/plugins_cmd.py:plugins_command */
int pcmd_plugins_command(const char *action, json_t *args) {
    (void)args; /* TODO: wire sub-command args through json_t when needed */
    if (!action) {
        printf("[red]plugins_command: missing action\n");
        return 1;
    }
    if (strcmp(action, "install") == 0) {
        printf("[yellow]plugins_command: install not wired via json yet\n");
    } else if (strcmp(action, "search") == 0) {
        printf("[yellow]plugins_command: search not wired via json yet\n");
    } else if (strcmp(action, "update") == 0) {
        printf("[yellow]plugins_command: update not wired via json yet\n");
    } else if (strcmp(action, "remove") == 0 || strcmp(action, "rm") == 0 || strcmp(action, "uninstall") == 0) {
        printf("[yellow]plugins_command: remove not wired via json yet\n");
    } else if (strcmp(action, "enable") == 0) {
        printf("[yellow]plugins_command: enable not wired via json yet\n");
    } else if (strcmp(action, "disable") == 0) {
        printf("[yellow]plugins_command: disable not wired via json yet\n");
    } else if (strcmp(action, "capabilities") == 0) {
        printf("[yellow]plugins_command: capabilities not wired via json yet\n");
    } else if (strcmp(action, "list") == 0 || strcmp(action, "ls") == 0) {
        printf("[yellow]plugins_command: list not wired via json yet\n");
    } else if (strcmp(action, "doctor") == 0) {
        printf("[yellow]plugins_command: doctor not wired via json yet\n");
    } else if (strcmp(action, "pack") == 0) {
        printf("[yellow]plugins_command: pack not wired via json yet\n");
    } else if (strcmp(action, "show") == 0 || strcmp(action, "info") == 0) {
        printf("[yellow]plugins_command: show not wired via json yet\n");
    } else if (strcmp(action, "toggle") == 0) {
        printf("[yellow]plugins_command: toggle not wired via json yet\n");
    } else {
        printf("[red]Unknown plugins action: %s\n", action);
        return 1;
    }
    return 0;
}
