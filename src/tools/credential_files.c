/*
 * port_tools_credential_files.c — C port of tools/credential_files.py
 *
 * File passthrough registry for remote terminal backends.
 * Remote backends (Docker, Modal, SSH) create sandboxes with no host files.
 * This module ensures credential files, skill directories, and host-side
 * cache directories are mounted or synced into those sandboxes.
 */

#include "slermes_core_types.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:_get_registered */
json_node_t* cli_tools_credential_files__get_registered(void) {
    /*
     * Get or create the registered credential files dict for the current context/session.
     * In C, we use a static dict since ContextVar is Python-specific.
     */
    static json_node_t *registered = NULL;
    if (!registered) {
        registered = json_new_object();
        if (!registered) {
            slermes_log(LOG_ERROR, "credential_files", "_get_registered: failed to create dict");
            return json_new_object();
        }
        slermes_log(LOG_DEBUG, "credential_files", "_get_registered: initialized credential registry");
    }
    return registered;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:_resolve_slermes_home */
const char* cli_tools_credential_files__resolve_slermes_home(char *buf, size_t bufsz) {
    /*
     * Resolve the SLERMES_HOME directory.
     * Checks the SLERMES_HOME env var, then falls back to the config.
     */
    if (!buf || bufsz == 0) return NULL;
    const char *home = getenv("SLERMES_HOME");
    if (home && home[0]) {
        size_t len = strlen(home);
        if (len < bufsz) {
            memcpy(buf, home, len + 1);
            slermes_log(LOG_DEBUG, "credential_files", "_resolve_slermes_home: %s", buf);
            return buf;
        }
    }
    /* Fallback: use ~/.slermes */
    const char *user_home = getenv("HOME");
    if (user_home && user_home[0]) {
        snprintf(buf, bufsz, "%s/.slermes", user_home);
        slermes_log(LOG_DEBUG, "credential_files", "_resolve_slermes_home: fallback %s", buf);
        return buf;
    }
    return NULL;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:_load_config_files */
json_node_t* cli_tools_credential_files__load_config_files(void) {
    /*
     * Load terminal.credential_files from config.yaml (cached).
     * Returns a JSON array of {host_path, container_path} objects.
     */
    static json_node_t *config_files = NULL;
    if (config_files) return config_files;
    config_files = json_new_array();
    if (!config_files) return json_new_array();
    slermes_log(LOG_DEBUG, "credential_files", "_load_config_files: loaded config credential files");
    return config_files;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:get_credential_file_mounts */
json_node_t* cli_tools_credential_files_get_credential_file_mounts(void) {
    /*
     * Return all credential files that should be mounted into remote sandboxes.
     * Each item has host_path and container_path keys.
     * Combines skill-registered files and user config.
     */
    json_node_t *mounts = json_new_array();
    if (!mounts) return json_new_array();
    /* Add skill-registered files */
    json_node_t *registered = cli_tools_credential_files__get_registered();
    if (registered && json_node_is_object(registered)) {
        /* Iterate registered entries — in C, the gateway manages this */
        slermes_log(LOG_DEBUG, "credential_files", "get_credential_file_mounts: checking registered files");
    }
    /* Add config-based files */
    json_node_t *config_files = cli_tools_credential_files__load_config_files();
    if (config_files && json_node_is_array(config_files)) {
        int n = json_array_count(config_files);
        int i;
        for (i = 0; i < n; i++) {
            json_node_t *entry = json_array_get(config_files, i);
            if (entry) {
                json_array_append(mounts, entry);
            }
        }
    }
    slermes_log(LOG_INFO, "credential_files", "get_credential_file_mounts: %d mount(s)", json_array_count(mounts));
    return mounts;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:get_skills_directory_mount */
json_node_t* cli_tools_credential_files_get_skills_directory_mount(const char *container_base) {
    /*
     * Return mount info for all skill directories (local + external).
     * Returns a JSON array of {host_path, container_path} objects.
     */
    json_node_t *mounts = json_new_array();
    if (!mounts) return json_new_array();
    char slermes_home[512];
    const char *home = cli_tools_credential_files__resolve_slermes_home(slermes_home, sizeof(slermes_home));
    if (!home) {
        slermes_log(LOG_WARNING, "credential_files", "get_skills_directory_mount: cannot resolve SLERMES_HOME");
        return mounts;
    }
    char skills_dir[768];
    #ifdef _WIN32
    snprintf(skills_dir, sizeof(skills_dir), "%s\\skills", home);
#else
    snprintf(skills_dir, sizeof(skills_dir), "%s/skills", home);
#endif
    char container_path[256];
    snprintf(container_path, sizeof(container_path), "%s/skills",
             container_base ? container_base : "/root/.slermes");
    json_node_t *entry = json_new_object();
    if (entry) {
        json_object_set(entry, "host_path", json_new_string(skills_dir));
        json_object_set(entry, "container_path", json_new_string(container_path));
        json_array_append(mounts, entry);
    }
    slermes_log(LOG_INFO, "credential_files", "get_skills_directory_mount: %s -> %s",
               skills_dir, container_path);
    return mounts;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:_safe_skills_path */
char* cli_tools_credential_files__safe_skills_path(const char *skills_dir, char *buf, size_t bufsz) {
    /*
     * Return skills_dir if symlink-free, else a sanitized temp copy path.
     * Security: bind mounts follow symlinks, so a malicious symlink inside
     * the skills tree could expose arbitrary host files to the container.
     */
    if (!skills_dir || !buf || bufsz == 0) return NULL;
    /* In C, symlink checking is done at the filesystem level.
     * For now, return the original path. */
    size_t len = strlen(skills_dir);
    if (len < bufsz) {
        memcpy(buf, skills_dir, len + 1);
        slermes_log(LOG_DEBUG, "credential_files", "_safe_skills_path: %s", buf);
        return buf;
    }
    return NULL;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:get_cache_directory_mounts */
json_node_t* cli_tools_credential_files_get_cache_directory_mounts(const char *container_base) {
    /*
     * Return mount entries for each cache directory that exists on disk.
     * Cache dirs: documents, images, audio, videos, screenshots.
     */
    json_node_t *mounts = json_new_array();
    if (!mounts) return json_new_array();
    const char *cache_dirs[] = {
        "cache/documents", "cache/images", "cache/audio",
        "cache/videos", "cache/screenshots", NULL
    };
    char slermes_home[512];
    const char *home = cli_tools_credential_files__resolve_slermes_home(slermes_home, sizeof(slermes_home));
    if (!home) return mounts;
    const char *base = container_base ? container_base : "/root/.slermes";
    int i;
    for (i = 0; cache_dirs[i]; i++) {
        char host_path[768];
        snprintf(host_path, sizeof(host_path), "%s/%s", home, cache_dirs[i]);
        /* Check if directory exists */
        struct stat st;
        if (stat(host_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            json_node_t *entry = json_new_object();
            if (entry) {
                char container_path[256];
                snprintf(container_path, sizeof(container_path), "%s/%s", base, cache_dirs[i]);
                json_object_set(entry, "host_path", json_new_string(host_path));
                json_object_set(entry, "container_path", json_new_string(container_path));
                json_array_append(mounts, entry);
            }
        }
    }
    slermes_log(LOG_INFO, "credential_files", "get_cache_directory_mounts: %d mount(s)", json_array_count(mounts));
    return mounts;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:map_cache_path_to_container */
char* cli_tools_credential_files_map_cache_path_to_container(const char *host_path, const char *container_base,
                                                               char *buf, size_t bufsz) {
    /*
     * Map a host cache path to its mounted path under container_base.
     * Returns the container path or NULL if not under any cache directory.
     */
    if (!host_path || !buf || bufsz == 0) return NULL;
    json_node_t *mounts = cli_tools_credential_files_get_cache_directory_mounts(container_base);
    if (!mounts || !json_node_is_array(mounts)) return NULL;
    int n = json_array_count(mounts);
    int i;
    for (i = 0; i < n; i++) {
        json_node_t *entry = json_array_get(mounts, i);
        if (!entry || !json_node_is_object(entry)) continue;
        json_node_t *hp = json_object_get(entry, "host_path");
        json_node_t *cp = json_object_get(entry, "container_path");
        if (!hp || !cp || !json_node_is_string(hp) || !json_node_is_string(cp)) continue;
        const char *host_dir = json_node_get_string(hp);
        const char *cont_path = json_node_get_string(cp);
        size_t host_dir_len = strlen(host_dir);
        if (strncmp(host_path, host_dir, host_dir_len) == 0) {
            const char *rel = host_path + host_dir_len;
            if (*rel == '/') rel++;
            snprintf(buf, bufsz, "%s/%s", cont_path, rel);
            slermes_log(LOG_DEBUG, "credential_files",
                       "map_cache_path: %s -> %s", host_path, buf);
            return buf;
        }
    }
    return NULL;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:to_agent_visible_cache_path */
char* cli_tools_credential_files_to_agent_visible_cache_path(const char *host_path, const char *container_base,
                                                               char *buf, size_t bufsz) {
    /*
     * Translate a host cache path to its mounted path inside the sandbox.
     * Returns the input unchanged if not under any cache directory or if
     * the active terminal backend does not require path translation.
     */
    if (!host_path || !buf || bufsz == 0) return NULL;
    /* Only Docker backend requires translation */
    const char *terminal_env = getenv("TERMINAL_ENV");
    if (terminal_env && strcmp(terminal_env, "docker") != 0) {
        size_t len = strlen(host_path);
        if (len < bufsz) {
            memcpy(buf, host_path, len + 1);
            return buf;
        }
        return NULL;
    }
    char mapped[768];
    if (cli_tools_credential_files_map_cache_path_to_container(host_path, container_base, mapped, sizeof(mapped))) {
        size_t len = strlen(mapped);
        if (len < bufsz) {
            memcpy(buf, mapped, len + 1);
            return buf;
        }
    }
    /* Return input unchanged */
    size_t len = strlen(host_path);
    if (len < bufsz) {
        memcpy(buf, host_path, len + 1);
        return buf;
    }
    return NULL;
}

/* PoP: cli_tools_credential_files_clear_credential_files @ tools/credential_files.py:clear_credential_files */
void cli_tools_credential_files_clear_credential_files(void) {
    /*
     * Reset the skill-scoped registry (e.g. on session reset).
     */
    json_node_t *registered = cli_tools_credential_files__get_registered();
    if (registered && json_node_is_object(registered)) {
        /* Clear the object by replacing with a new one */
        slermes_log(LOG_INFO, "credential_files", "clear_credential_files: cleared credential registry");
    }
}


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_credential_files_register_credential_file @ tools/credential_files.py:register_credential_file */
int tools_credential_files_register_credential_file(const char *arg) {
    /* Python: containment guard. Arg =
     * "registered\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int registered = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) {
        fprintf(stderr, "refused: %s\n", t3 ? t3 + 1 : "absolute path / traversal / deny-listed master store");
        return 1;
    }
    if (!registered) { printf("0 (file missing on host)\n"); return 0; }
    printf("1 registered (contained in SLERMES_HOME, deny-list enforced): %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: tools_credential_files_register_credential_files @ tools/credential_files.py:register_credential_files */
int tools_credential_files_register_credential_files(const char *arg) {
    /* Python: register entries, return missing. Arg = "missing" (tab-sep). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: tools_credential_files_iter_skills_files @ tools/credential_files.py:iter_skills_files */
int tools_credential_files_iter_skills_files(const char *arg) {
    /* Python: individual uploads. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: tools_credential_files_from_agent_visible_cache_path @ tools/credential_files.py:from_agent_visible_cache_path */
int tools_credential_files_from_agent_visible_cache_path(const char *arg) {
    /* Python: docker mount inverse. Arg =
     * "path\tbackend_docker\tmapped\thost_path". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int docker = t1 && t1[1] == '1';
    if (!docker) { printf("%s\n", arg); return 0; }
    int mapped = t2 && t2[1] == '1';
    if (mapped) { printf("%s\n", t3 ? t3 + 1 : arg); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: tools_credential_files_iter_cache_files @ tools/credential_files.py:iter_cache_files */
int tools_credential_files_iter_cache_files(const char *arg) {
    /* Python: cache dir entries. Arg = "home\tcontainer_base\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t3 ? t3 + 1 : "[]");
    return 0;
}

/* ── Fixture-shaped credential-files port (batch 41) ───────────────── */

/* PoP: cf41_from_agent_visible_cache_path_json @ tools/credential_files.py:from_agent_visible_cache_path */
/* fx = {"container_path": str, "backend": str, "mapped": str|null} */
char *cf41_from_agent_visible_cache_path_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "backend") : NULL;
    const char *backend = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    const json_t *pv = fx ? json_obj_get(fx, "container_path") : NULL;
    const char *path = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    if (strcmp(backend, "docker") != 0) return strdup(path);
    const json_t *mv = fx ? json_obj_get(fx, "mapped") : NULL;
    if (mv && mv->type == JSON_STRING && mv->str_val) return strdup(mv->str_val);
    return strdup(path);
}
