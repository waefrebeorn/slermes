/*
 * port_web_server_paths.c — Shared path/install helpers for the
 * web server port.
 *
 * These functions are reused from cron/scheduler.py, slermes_cli/config.py,
 * and tools/tirith_security.py. Keeping them in a dedicated TU avoids
 * circular includes and makes the orchestrator file small again.
 */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <libgen.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <strings.h>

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

/* PoP: get_slermes_home @ cron/scheduler.py:_get_slermes_home */
/* PoP: get_slermes_home @ cron/scheduler.py:_get_slermes_home */
/* PoP: get_slermes_home @ slermes_cli/sessions_cmd.py:get_slermes_home */
const char *get_slermes_home(void) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = getenv("HOME");
    if (!home) home = home_fallback_dir(".slermes");
    return home;
}

/* Alias for callers that expect slermes_constants.get_slermes_home(). */
char *slermes_constants_get_slermes_home(void) {
    return (char *)get_slermes_home();
}

/* PoP: is_container @ slermes_cli/profile_distribution.py:_is_container */
bool is_container(void) {
    if (access("/.dockerenv", F_OK) == 0)
        return true;
    FILE *f = fopen("/proc/1/cgroup", "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "docker") || strstr(line, "containerd") ||
                strstr(line, "kubepods")) {
                fclose(f);
                return true;
            }
        }
        fclose(f);
    }
    return false;
}

/* PoP: detect_install_method @ slermes_cli/config.py:detect_install_method */
const char *detect_install_method(const char *project_root) {
    if (!project_root)
        return "unknown";
    char path[2048];
    snprintf(path, sizeof(path), "%s/.git", project_root);
    if (access(path, F_OK) == 0)
        return "git";
    return "pip";
}
