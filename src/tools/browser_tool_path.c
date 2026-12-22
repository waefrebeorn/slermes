#include "slermes_posix_compat.h"
/*
 * browser_tool_path.c — focused concern module extracted from
 * port_browser_tool.c (refactor-first monolith split). Port of
 * tools/browser_tool.py. Self-contained, opaque struct, minimal includes.
 */

#include "browser_tool_path.h"
#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/wait.h>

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

struct browser_tool_path {
    int unused;
};

browser_tool_path_t *browser_tool_path_init(void) { return calloc(1, sizeof(browser_tool_path_t)); }
void browser_tool_path_cleanup(browser_tool_path_t *s) { free(s); }

/* PoP: browser_discover_homebrew_node_dirs @ tools/browser_tool.py:_discover_homebrew_node_dirs */
char *browser_discover_homebrew_node_dirs(void)
{
    /* Find Homebrew versioned Node.js bin directories */
    char *result = malloc(4096);
    if (!result) return NULL;
    result[0] = '\0';

    const char *homebrew_opt = "/opt/homebrew/opt";
    DIR *dir = opendir(homebrew_opt);
    if (dir) {
        struct dirent *entry;
        bool first = true;
        while ((entry = readdir(dir)) != NULL) {
            if (strncmp(entry->d_name, "node", 4) == 0 && strcmp(entry->d_name, "node") != 0) {
                char bin_dir[4096];
                snprintf(bin_dir, sizeof(bin_dir), "%s/%s/bin", homebrew_opt, entry->d_name);
                if (access(bin_dir, F_OK) == 0) {
                    if (!first) strcat(result, ":");
                    strcat(result, bin_dir);
                    first = false;
                }
            }
        }
        closedir(dir);
    }
    return result;
}

/* PoP: browser_browser_candidate_path_dirs @ tools/browser_tool.py:_browser_candidate_path_dirs */
char *browser_browser_candidate_path_dirs(void)
{
    /* Return ordered browser CLI PATH candidates */
    const char *slermes_home = getenv("SLERMES_HOME");
    if (!slermes_home) slermes_home = home_fallback_dir(".slermes");

    char *result = malloc(8192);
    if (!result) return NULL;
    result[0] = '\0';

    char *discover = browser_discover_homebrew_node_dirs();
    if (discover && discover[0]) {
        strcat(result, discover);
        strcat(result, ":");
    }
    free(discover);

    /* Add standard paths */
    strcat(result, "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin");
    return result;
}

/* PoP: browser_merge_browser_path @ tools/browser_tool.py:_merge_browser_path */
char *browser_merge_browser_path(const char *existing_path)
{
    /* Prepend browser-specific PATH fallbacks without reordering existing entries */
    if (!existing_path) existing_path = "";

    char *candidates = browser_browser_candidate_path_dirs();
    if (!candidates) return strdup(existing_path);

    size_t cap = strlen(candidates) + strlen(existing_path) + 256;
    char *result = malloc(cap);
    if (!result) {
        free(candidates);
        return strdup(existing_path);
    }
    result[0] = '\0';

    /* Track existing path parts */
    char *existing_parts[256];
    int existing_count = 0;
    char *existing_copy = strdup(existing_path);
    if (existing_copy) {
        char *tok = strtok(existing_copy, ":");
        while (tok && existing_count < 256) {
            existing_parts[existing_count++] = strdup(tok);
            tok = strtok(NULL, ":");
        }
    }

    /* Add candidate directories that aren't already in PATH */
    char *cand_copy = strdup(candidates);
    char *tok = strtok(cand_copy, ":");
    while (tok) {
        bool found = false;
        for (int i = 0; i < existing_count; i++) {
            if (strcmp(tok, existing_parts[i]) == 0) {
                found = true;
                break;
            }
        }
        if (!found && access(tok, F_OK) == 0) {
            if (result[0]) strcat(result, ":");
            strcat(result, tok);
        }
        tok = strtok(NULL, ":");
    }
    free(cand_copy);

    /* Append existing PATH */
    if (existing_path[0]) {
        if (result[0]) strcat(result, ":");
        strcat(result, existing_path);
    }

    /* Cleanup */
    for (int i = 0; i < existing_count; i++) free(existing_parts[i]);
    free(existing_copy);
    free(candidates);

    return result;
}


/* ── tools/browser_tool.py REAL_GAP closures (npx resolution) ────────── */

/* shutil.which(name, path=...) equivalent. Caller frees; NULL if absent. */
static char *bt_path_which(const char *name, const char *path_override) {
    const char *path = (path_override && *path_override) ? path_override
                                                         : getenv("PATH");
    if (!path || !*path) path = "/usr/bin:/bin";
    char *dup = strdup(path);
    if (!dup) return NULL;
    char *out = NULL;
    char *save = NULL;
    for (char *dir = strtok_r(dup, ":", &save); dir;
         dir = strtok_r(NULL, ":", &save)) {
        char *cand = NULL;
        if (asprintf(&cand, "%s/%s", dir, name) < 0) { cand = NULL; break; }
        if (access(cand, X_OK) == 0) { out = cand; break; }
        free(cand);
    }
    free(dup);
    return out;
}

/* node_tool_runnable: a candidate is trusted only when it executes. */
static int bt_path_node_tool_runnable(const char *path) {
    if (!path) return 0;
    /* Was fork + dup2(/dev/null) + execl + waitpid. The seam does the redirection and the
     * waiting, and gets the same "did it run and exit 0" answer on both platforms. */
    char *argv[3];
    argv[0] = (char *)path;
    argv[1] = (char *)"--version";
    argv[2] = NULL;
    slermes_pid_t pid = slermes_spawn_in(NULL, argv, 1);
    if (pid == (slermes_pid_t)-1) return 0;
    int status = -1;
    if (slermes_wait(pid, 30000, &status) != SLERMES_WAIT_EXITED) return 0;
    return status == 0;
}

/* PoP: browser_resolve_npx_bin @ tools/browser_tool.py:_resolve_npx_bin */
char *browser_resolve_npx_bin(void) {
    /* Resolve a runnable npx binary, preferring the Slermes-managed/Homebrew
     * extended search over a bare ambient PATH lookup — every candidate is
     * validated before being trusted so a broken system npx cannot shadow a
     * healthy managed one. */
    extern char *browser_merge_browser_path(const char *existing_path);
    char *extended = browser_merge_browser_path("");
    if (extended && *extended) {
        char *extended_npx = bt_path_which("npx", extended);
        if (extended_npx && bt_path_node_tool_runnable(extended_npx)) {
            free(extended);
            return extended_npx;
        }
        free(extended_npx);
    }
    free(extended);
    char *npx = bt_path_which("npx", NULL);
    if (npx && bt_path_node_tool_runnable(npx))
        return npx;
    free(npx);
    return NULL;
}
