/*
 * paths.c — Path resolution for Slermes C (P21: slermes_constants port).
 * Resolves SLERMES_HOME, XDG-style subdirs, and profile-aware paths.
 */


/* PoP: Slermes paths (port of slermes_constants) */

#include "slermes_core_types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <shlobj.h>
#endif

/* Active profile name (NULL means default/unset) */
static char active_profile[64] = "";

/* ================================================================
 *  Internal: resolve base SLERMES_HOME directory
 * ================================================================ */

void slermes_user_home(char *buf, size_t sz);  /* public: see below */

static void resolve_slermes_home(char *buf, size_t sz) {
    /* slermes_get_home(NULL, 0) is a documented no-op (config_py_io.c:279 asks
     * for "ensure home"). Without this guard the function fell through to
     * slermes_user_home (which returns immediately for a NULL buffer) and then
     * called strlen(NULL): SIGSEGV inside _load_config_impl, i.e. the port
     * could not read its own config in a process whose caller used the no-op
     * form. */
    if (!buf || sz == 0) return;
    extern const char *hc_get_slermes_home_override(void);
    const char *ov = hc_get_slermes_home_override();
    if (ov && *ov) { snprintf(buf, sz, "%s", ov); return; }
    const char *env = getenv("SLERMES_HOME");
        if (!env || !env[0]) env = getenv("SLERMES_HOME");
        if (env && env[0]) {
            snprintf(buf, sz, "%s", env);
            return;
        }
    slermes_user_home(buf, sz);
    size_t n = strlen(buf);
    /* Join with the platform separator and NORMALISE what is already there: slermes_user_home can
     * hand back a POSIX-style home, and "%s/.slermes" then produced "C:\\Users\\x/.slermes" -- a
     * mixed path that Windows APIs accept but that never compares equal to the same directory spelled
     * with backslashes. Every consumer that builds or compares paths inherited the inconsistency. */
    while (n > 1 && (buf[n - 1] == '/' || buf[n - 1] == '\\')) n--;
#ifdef _WIN32
    for (size_t k = 0; k < n; k++) if (buf[k] == '/') buf[k] = '\\';
    snprintf(buf + n, sz > n ? sz - n : 0, "\\.slermes");
#else
    snprintf(buf + n, sz > n ? sz - n : 0, "/.slermes");
#endif
}

/* Where the Windows profile actually is.
 *
 * getenv("HOME") is not it: launched from MSYS bash it reads /home/<user>, and from a stripped
 * environment it is unset while USERPROFILE is empty too -- which produced
 * 'C:\msys64\home\<user>/.slermes/config.yaml' (no config, no skills, empty tool set) while
 * C:\Users\<user>\.slermes\config.yaml sat there. Ask Windows when the environment cannot say. */
void slermes_user_home(char *buf, size_t sz) {
    if (!buf || sz == 0) return;
    buf[0] = '\0';

    /* MSYS rewrites HOME to its own fake profile (C:\msys64\home\<user>), which looks like a
     * Windows path and quietly won over the real one: the server reported "No config" while
     * C:\Users\<user>\.slermes\config.yaml existed. Ask Windows first, and refuse an MSYS home. */
    const char *prof = getenv("USERPROFILE");
    if (prof && prof[0] && !strstr(prof, "\\msys64\\") && !strstr(prof, "/msys64/")) {
        snprintf(buf, sz, "%s", prof);
        return;
    }

#ifdef _WIN32
    char tmp[MAX_PATH];
    if (SHGetFolderPathA(NULL, 0x0028 /* CSIDL_PROFILE */, NULL, 0, tmp) == S_OK && tmp[0]) {
        snprintf(buf, sz, "%s", tmp);
        return;
    }
#endif

    const char *home = getenv("HOME");
    if (home && home[0] && !strstr(home, "msys64")) { snprintf(buf, sz, "%s", home); return; }
    snprintf(buf, sz, "%s", "/tmp");
}

/* ================================================================
 *  Public API
 * ================================================================ */

/* Mirror of Python tempfile.gettempdir(): TMPDIR, then TMP, then TEMP,
 * then the platform default (GetTempPathA on Windows, /tmp elsewhere). */
void slermes_temp_dir(char *buf, size_t sz) {
    if (!buf || sz == 0) return;
    buf[0] = '\0';
#ifdef _WIN32
    if (GetTempPathA((DWORD)sz, buf) > 0) {
        size_t n = strlen(buf);
        while (n > 1 && (buf[n - 1] == '\\' || buf[n - 1] == '/')) buf[--n] = '\0';
        return;
    }
#endif
    const char *names[] = {"TMPDIR", "TMP", "TEMP"};
    size_t i;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        const char *v = getenv(names[i]);
        if (v && v[0]) { snprintf(buf, sz, "%s", v); return; }
    }
    snprintf(buf, sz, "%s", "/tmp");
}

void slermes_get_home(char *buf, size_t sz) {
    resolve_slermes_home(buf, sz);
}

void slermes_config_dir(char *buf, size_t sz) {
    slermes_get_home(buf, sz);
    /* Already points to ~/.slermes/ which IS the config dir */
}

void slermes_data_dir(char *buf, size_t sz) {
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof(home));
    snprintf(buf, sz, "%s/data", home);
}

void slermes_cache_dir(char *buf, size_t sz) {
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof(home));
    snprintf(buf, sz, "%s/cache", home);
}

void slermes_log_dir(char *buf, size_t sz) {
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof(home));
    snprintf(buf, sz, "%s/logs", home);
}

void slermes_resolve_path(const char *sub, char *buf, size_t sz) {
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof(home));
    if (sub && sub[0])
        snprintf(buf, sz, "%s/%s", home, sub);
    else
        snprintf(buf, sz, "%s", home);
}

void slermes_display_home(void) {
    char buf[SLERMES_PATH_MAX];

    slermes_get_home(buf, sizeof(buf));
    printf("SLERMES_HOME:  %s\n", buf);

    slermes_config_dir(buf, sizeof(buf));
    printf("Config dir:    %s\n", buf);

    slermes_data_dir(buf, sizeof(buf));
    printf("Data dir:      %s\n", buf);

    slermes_cache_dir(buf, sizeof(buf));
    printf("Cache dir:     %s\n", buf);

    slermes_log_dir(buf, sizeof(buf));
    printf("Log dir:       %s\n", buf);

    const char *profile = slermes_get_profile();
    if (profile && profile[0])
        printf("Profile:       %s\n", profile);
    else
        printf("Profile:       (default)\n");
}

void slermes_set_profile(const char *name) {
    if (name && name[0])
        snprintf(active_profile, sizeof(active_profile), "%s", name);
    else
        active_profile[0] = '\0';
}

/* Port of Python agent/coding_context.py:get_profile(). */
const char *slermes_get_profile(void) {
    return active_profile[0] ? active_profile : NULL;
}
