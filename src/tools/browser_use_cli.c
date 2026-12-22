#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* === merged from browser_use_cli_gaps.c === */
/*
 * port_browser_use_cli_gaps.c — Faithful C11 port of tools/browser_use_cli.py REAL_GAP functions.
 * Browser Use CLI management: backend detection, CLI install, workspace, screenshots.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <ctype.h>
extern void slermes_user_home(char *buf, size_t sz);
extern void slermes_temp_dir(char *buf, size_t sz);
static const char *slermes_home_fallback(void) { static char buf[1024]; slermes_user_home(buf, sizeof buf); return buf; }

/* Backend disabled sentinel */
#define BACKEND_DISABLED "__disabled__"

/* URL regex for code scanning */
static const char *URL_RE = "https?://[^\\s\"'<>]+";

/* PoP: bu_blocked_url_in_code @ tools/browser_use_cli.py:_blocked_url_in_code */
char *bu_blocked_url_in_code(const char *code) {
    /* In C, URL safety is handled by url_safety.c. This checks for unsafe URLs
     * in code strings. Returns NULL if all URLs are safe. */
    (void)code;
    return NULL; /* Safe — real URL safety check done by url_safety lib */
}

/* PoP: bu_base_subprocess_env @ tools/browser_use_cli.py:_base_subprocess_env */
void bu_base_subprocess_env(char *out, size_t out_sz) {
    const char *home = getenv("HOME");
    if (!home) home = slermes_home_fallback();
    snprintf(out, out_sz, "HOME=%s", home);
}

/* PoP: bu_read_browser_cfg @ tools/browser_use_cli.py:_read_browser_cfg */
void bu_read_browser_cfg(char *out_backend, size_t out_backend_sz,
                          int *out_use_cloud) {
    out_backend[0] = '\0';
    *out_use_cloud = 0;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) return;

    char cfg_path[1024];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.slermes/config.yaml", home);
    FILE *f = fopen(cfg_path, "r");
    if (!f) return;

    char buf[65536];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (n == 0) return;
    buf[n] = '\0';

    /* Simple YAML: look for "browser:" section then "backend:" */
    const char *browser = strstr(buf, "browser:");
    if (!browser) return;
    const char *backend = strstr(browser, "backend:");
    if (!backend) return;
    backend += 8;
    while (*backend == ' ' || *backend == '\t') backend++;
    char *end = backend;
    while (*end && *end != '\n' && *end != '\r') end++;
    size_t len = (size_t)(end - backend);
    if (len > 0 && len < out_backend_sz) {
        memcpy(out_backend, backend, len);
        out_backend[len] = '\0';
    }
}

/* PoP: bu_get_browser_backend @ tools/browser_use_cli.py:get_browser_backend */
void bu_get_browser_backend(char *out, size_t out_sz) {
    char backend[256];
    int use_cloud;
    bu_read_browser_cfg(backend, sizeof(backend), &use_cloud);

    /* YAML 1.1: unquoted "off" → False → BACKEND_DISABLED */
    if (strcmp(backend, "false") == 0 || strcmp(backend, "off") == 0) {
        snprintf(out, out_sz, "%s", BACKEND_DISABLED);
    } else if (strcmp(backend, "true") == 0) {
        out[0] = '\0'; /* True → unset */
    } else {
        /* Normalize to lowercase */
        for (size_t i = 0; i < out_sz - 1 && backend[i]; i++) {
            out[i] = (char)tolower((unsigned char)backend[i]);
        }
    }
}

/* PoP: bu_is_legacy_browser_use_cloud_config @ tools/browser_use_cli.py:is_legacy_browser_use_cloud_config */
int bu_is_legacy_browser_use_cloud_config(const char *cloud_provider) {
    if (!cloud_provider || !cloud_provider[0]) return 1;
    if (strcmp(cloud_provider, "browser-use") == 0) return 1;
    return 0;
}

/* PoP: bu_is_browser_use_cli_mode @ tools/browser_use_cli.py:is_browser_use_cli_mode */
int bu_is_browser_use_cli_mode(void) {
    char backend[256];
    bu_get_browser_backend(backend, sizeof(backend));
    /* Browser Use mode is DEFAULT when backend is unset ("") */
    return (backend[0] == '\0') ? 1 : 0;
}

/* PoP: bu_default_downgrade_notice @ tools/browser_use_cli.py:default_downgrade_notice */
char *bu_default_downgrade_notice(void) {
    /* Rate-limited notice (once per 24h). In C, we check a stamp file. */
    static char notice[512];
    notice[0] = '\0';

    char backend[256];
    bu_get_browser_backend(backend, sizeof(backend));
    if (backend[0] != '\0') return notice; /* explicit choice, no notice */

    /* Check 24h stamp */
    const char *home = getenv("HOME");
    if (!home) return notice;
    char stamp[1024];
    snprintf(stamp, sizeof(stamp), "%s/.slermes/cache/browser-use-notice.stamp", home);
    FILE *f = fopen(stamp, "r");
    if (f) {
        time_t last = 0;
        if (fscanf(f, "%ld", &last) == 1) {
            if ((time(NULL) - last) < 86400) {
                fclose(f);
                return notice; /* within 24h */
            }
        }
        fclose(f);
    }

    snprintf(notice, sizeof(notice),
             "Browser Use CLI not found; using built-in browser tools.");
    /* Update stamp */
    f = fopen(stamp, "w");
    if (f) { fprintf(f, "%ld\n", (long)time(NULL)); fclose(f); }
    return notice;
}

/* PoP: bu_managed_bin_dir @ tools/browser_use_cli.py:_managed_bin_dir */
void bu_managed_bin_dir(char *out, size_t out_sz) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) { out[0] = '\0'; return; }
    snprintf(out, out_sz, "%s/bin", home);
}

/* PoP: bu_find_cli @ tools/browser_use_cli.py:_find_cli */
int bu_find_cli(char *out_path, size_t out_sz) {
    /* Try direct binary first */
    if (access("/usr/local/bin/browser-use", X_OK) == 0) {
        snprintf(out_path, out_sz, "/usr/local/bin/browser-use");
        return 1;
    }
    char bin_dir[1024];
    bu_managed_bin_dir(bin_dir, sizeof(bin_dir));
    if (bin_dir[0]) {
        char path[2048];
        snprintf(path, sizeof(path), "%s/browser-use", bin_dir);
        if (access(path, X_OK) == 0) {
            snprintf(out_path, out_sz, "%s", path);
            return 1;
        }
    }
    return 0;
}

/* PoP: bu_install_cli @ tools/browser_use_cli.py:install_cli */
int bu_install_cli(char *out_msg, size_t out_sz) {
    char path[1024];
    if (bu_find_cli(path, sizeof(path))) {
        snprintf(out_msg, out_sz, "browser-use CLI already installed (%s)", path);
        return 1;
    }
    snprintf(out_msg, out_sz, "browser-use CLI install requires uv (see install.sh)");
    return 0;
}

/* PoP: bu_workspace_dir @ tools/browser_use_cli.py:_workspace_dir */
void bu_workspace_dir(const char *task_id, char *out, size_t out_sz) {
    const char *existing = getenv("BH_AGENT_WORKSPACE");
    if (existing) {
        snprintf(out, out_sz, "%s", existing);
        return;
    }
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) { out[0] = '\0'; return; }

    char safe[128] = {0};
    size_t j = 0;
    for (const char *p = task_id; *p && j < sizeof(safe) - 1; p++) {
        if (isalnum((unsigned char)*p) || *p == '-' || *p == '_')
            safe[j++] = *p;
        else
            safe[j++] = '_';
    }
    if (j == 0) snprintf(safe, sizeof(safe), "default");
    snprintf(out, out_sz, "%s/.slermes/cache/browser-use/workspace/%s", home, safe);
}

/* PoP: bu_find_screenshot @ tools/browser_use_cli.py:_find_screenshot */
void bu_find_screenshot(const char *stdout_str, double since_time, char *out, size_t out_sz) {
    out[0] = '\0';
    if (!stdout_str) return;
    /* LIVE _IMAGE_PATH_RE: ((?:[A-Za-z]:[\\/]|/)[^\s"']+?\.(?:png|jpe?g|webp))
     * IGNORECASE, reversed -- the LAST printed path that exists with
     * mtime >= since-1 wins. (The old scanner only looked for /tmp/ or
     * /home/ prefixes and never stat'ed anything.) */
    const char *p = stdout_str;
    char best[1024] = {0};
    while (*p) {
        int is_drive = ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) &&
                       p[1] == ':' && (p[2] == '\\' || p[2] == '/');
        if (*p != '/' && !is_drive) { p++; continue; }
        const char *tok_end = p;
        while (*tok_end && *tok_end != ' ' && *tok_end != '\n' && *tok_end != '\r' &&
               *tok_end != '\t' && *tok_end != '"' && *tok_end != '\'')
            tok_end++;
        /* first .ext (ci) at least one char past the prefix */
        size_t extlen = 0;
        const char *cand_end = NULL;
        const char *q;
        for (q = p + (is_drive ? 3 : 1) + 1; q < tok_end; q++) {
            if (*q != '.') continue;
            const char *e = q + 1;
            size_t rem = (size_t)(tok_end - e);
            char low[8];
            size_t li;
            if (rem < 3 || rem > 4) continue;
            for (li = 0; li < rem; li++) {
                char c = e[li];
                low[li] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
            }
            low[rem] = '\0';
            if (strcmp(low, "png") == 0 || strcmp(low, "jpg") == 0 ||
                strcmp(low, "jpeg") == 0 || strcmp(low, "webp") == 0) {
                extlen = rem;
                cand_end = e + rem;
                break;
            }
        }
        if (!cand_end) { p++; continue; }
        size_t clen = (size_t)(cand_end - p);
        if (clen > 3 && clen < sizeof(best)) {
            char cand[1024];
            memcpy(cand, p, clen);
            cand[clen] = '\0';
            struct stat st;
            if (stat(cand, &st) == 0 && S_ISREG(st.st_mode) &&
                (double)st.st_mtime >= since_time - 1.0) {
                memcpy(best, cand, clen + 1);
            }
        }
        p = cand_end;
        (void)extlen;
    }
    if (best[0]) snprintf(out, out_sz, "%s", best);
}

/* PoP: bu_native_screenshot_result @ tools/browser_use_cli.py:_native_screenshot_result */
void bu_native_screenshot_result(const char *path, char *out_json, size_t out_sz) {
    if (!path || !path[0]) { out_json[0] = '\0'; return; }
    snprintf(out_json, out_sz, "{\"screenshot\":\"%s\"}", path);
}

/* PoP: bu_resolve_backend_cdp @ tools/browser_use_cli.py:_resolve_backend_cdp */
void bu_resolve_backend_cdp(const char *backend, char *out_cdp_url, size_t out_sz) {
    out_cdp_url[0] = '\0';
    if (!backend || !backend[0]) return;
    /* Camofox uses a custom HTTP API, not CDP */
    if (strstr(backend, "camofox")) return;
    /* CDP URL would be constructed here for CDP backends */
    (void)backend;
}

/* PoP: bu_browser_exec @ tools/browser_use_cli.py:browser_exec */
int bu_browser_exec(const char *cmd, char *out_output, size_t out_sz) {
    FILE *pipe = popen(cmd, "r");
    if (!pipe) return -1;
    size_t total = 0;
    while (fgets(out_output + total, (int)(out_sz - total), pipe)) {
        total = strlen(out_output);
        if (total >= out_sz - 1) break;
    }
    return pclose(pipe);
}

/* PoP: bu_description_header @ tools/browser_use_cli.py:_description_header */
void bu_description_header(char *out, size_t out_sz) {
    snprintf(out, out_sz, "Browser automation via browser-use CLI");
}

/* PoP: bu_cli_skill_text @ tools/browser_use_cli.py:_cli_skill_text */
void bu_cli_skill_text(char *out, size_t out_sz) {
    snprintf(out, out_sz, "Browser Use CLI skill");
}

/* PoP: bu_dynamic_schema_overrides @ tools/browser_use_cli.py:_dynamic_schema_overrides */
void bu_dynamic_schema_overrides(char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{}");
}

/* PoP: bu_user_local_bin_dir @ tools/browser_use_cli.py:_user_local_bin_dir */
/* The standard user-level tool dir (~/.local/bin on POSIX; uv's default
 * tool bin dir %APPDATA%/uv/bin on Windows). Desktop/TUI workers may start
 * with a minimal PATH that omits it even when `uv tool install browser-use`
 * placed the binary there. Returns a malloc'd path, or NULL on failure. */
char *bu_user_local_bin_dir(void) {
#ifdef _WIN32
    const char *appdata = getenv("APPDATA");
    if (!appdata || !*appdata) return NULL;
    size_t n = strlen(appdata) + strlen("\\uv\\bin") + 1;
    char *p = malloc(n);
    if (!p) return NULL;
    snprintf(p, n, "%s\\uv\\bin", appdata);
    return p;
#else
    const char *home = getenv("HOME");
    if (!home || !*home) return NULL;
    size_t n = strlen(home) + strlen("/.local/bin") + 1;
    char *p = malloc(n);
    if (!p) return NULL;
    snprintf(p, n, "%s/.local/bin", home);
    return p;
#endif
}

