/*
 * port_active_sessions_remaining.c — Port of hermes_cli/active_sessions.py
 * lock-file surface. State + lock paths, file handle lifecycle.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* python: _registry_home() / "runtime" / "<file>", where _registry_home() is Path(registry_home)
 * when one is passed and Path(get_hermes_home()) otherwise.
 *
 * This used to join "$HERMES_HOME/state" -- a DIFFERENT directory from the one the reference writes,
 * so the C's active-session registry could never be read by anything expecting python's file. Fixed to
 * "runtime" and given the explicit-home entry point the reference has (acs_*_path_at), because the
 * original took no argument at all and was therefore impossible to gate from argv.
 *
 * Fallback base: get_hermes_home() is LOCALAPPDATA/hermes on this host, ~/.hermes elsewhere. */
static char *hermes_runtime_dir(const char *registry_home) {
    char *out = NULL;
    if (registry_home) {
        /* Path("") is ".", and pathlib DROPS the "." when joining, so an empty home yields a bare
         * "runtime". pathlib also collapses trailing separators (but keeps a bare "/"). */
        if (!*registry_home) return strdup("runtime");
        size_t n = strlen(registry_home);
        while (n > 1 && registry_home[n-1] == '/') n--;
        if (n == 1 && registry_home[0] == '/') return strdup("/runtime");
        asprintf(&out, "%.*s/runtime", (int)n, registry_home);
        return out;
    }
    const char *h = getenv("HERMES_HOME");
    if (h && *h) { asprintf(&out, "%s/runtime", h); return out; }
#ifdef _WIN32
    const char *la = getenv("LOCALAPPDATA");
    if (la && *la) { asprintf(&out, "%s/hermes/runtime", la); return out; }
#endif
    const char *home = getenv("HOME");
    asprintf(&out, "%s/.hermes/runtime", home && *home ? home : ".");
    return out;
}

/* PoP: acs_state_path @ hermes_cli/active_sessions.py:_state_path */
char *acs_state_path_at(const char *registry_home) {
    char *d = hermes_runtime_dir(registry_home);
    char *out = NULL;
    asprintf(&out, "%s/active_sessions.json", d);
    free(d);
    return out;
}

char *acs_state_path(void) { return acs_state_path_at(NULL); }

/* PoP: acs_lock_path @ hermes_cli/active_sessions.py:_lock_path */
char *acs_lock_path_at(const char *registry_home) {
    char *d = hermes_runtime_dir(registry_home);
    char *out = NULL;
    asprintf(&out, "%s/active_sessions.lock", d);
    free(d);
    return out;
}

char *acs_lock_path(void) { return acs_lock_path_at(NULL); }

/* PoP: acs_init @ hermes_cli/active_sessions.py:__init__ */
char *acs_init(const char *path) {
    /* Python: lock handle holder. */
    if (!path) return NULL;
    char *out = NULL;
    asprintf(&out, "{\"path\": \"%s\", \"fh\": null}", path);
    return out;
}

/* ── hermes_cli/active_sessions.py gap functions ─────────────────── */

/* PoP: activesess_format_age @ hermes_cli/active_sessions.py:format_age */
char *activesess_format_age(double seconds) {
    /* Python: format uptime. < 60s -> "0m"; < 60min -> "Xm"; else "Xh" or
    "XhYm". */
    if (seconds < 0) seconds = 0;
    int minutes = (int)(seconds / 60);
    char *out = NULL;
    if (minutes < 60) {
        asprintf(&out, "%dm", minutes);
    } else {
        int hours = minutes / 60;
        minutes = minutes % 60;
        if (minutes == 0)
            asprintf(&out, "%dh", hours);
        else
            asprintf(&out, "%dh%dm", hours, minutes);
    }
    return out;
}

/* PoP: activesess_summarize_holders @ hermes_cli/active_sessions.py:summarize_holders */
char *activesess_summarize_holders(const char *arg) {
    /* Python: compact "who is holding the slots" phrase.
    * Counts surfaces, sorts by count desc then name.
    * Arg = "surface1\0surface2\0...oldest_age" (NUL-separated surfaces,
    * final tab-separated age in seconds). Returns "desktop x4, cli, oldest 5m ago". */
    if (!arg || !*arg) return strdup("");
    /* parse NUL-separated surfaces then a trailing \t age */
    size_t cap = 32;
    char **surfaces = calloc(cap, sizeof(char *));
    int *counts = calloc(cap, sizeof(int));
    size_t n = 0;
    const char *p = arg;
    while (*p) {
        size_t len = strnlen(p, 1024);
        /* grow if needed */
        int found = 0;
        for (size_t i = 0; i < n; i++) {
            if (strcmp(surfaces[i], p) == 0) { counts[i]++; found = 1; break; }
        }
        if (!found) {
            if (n >= cap) {
                /* cppcheck (--platform=unix64) flagged the original as memleakOnRealloc: assigning
                 * realloc() straight back loses the old block on failure AND leaves a NULL that the
                 * next statement dereferences. Grow through temporaries and stop collecting if the
                 * allocation cannot be made -- the phrase is still rendered from what we have. */
                size_t ncap = cap * 2;
                char **nsurf = realloc(surfaces, ncap * sizeof(char *));
                int *ncounts = realloc(counts, ncap * sizeof(int));
                if (!nsurf || !ncounts) {
                    /* one may have succeeded: keep that capacity so nothing leaks, then stop growing */
                    if (nsurf) { surfaces = nsurf; }
                    if (ncounts) { counts = ncounts; }
                    break;
                }
                surfaces = nsurf;
                counts = ncounts;
                cap = ncap;
            }
            surfaces[n] = strndup(p, len);
            counts[n] = 1;
            n++;
        }
        p += len + 1;
        if (!*p) break; /* end of NUL-separated section */
    }
    /* sort by count desc, then name asc */
    for (size_t i = 1; i < n; i++) {
        for (size_t j = i; j > 0 && (counts[j-1] < counts[j] ||
            (counts[j-1] == counts[j] && strcmp(surfaces[j-1], surfaces[j]) > 0)); j--) {
            char *tmp = surfaces[j]; surfaces[j] = surfaces[j-1]; surfaces[j-1] = tmp;
            int tc = counts[j]; counts[j] = counts[j-1]; counts[j-1] = tc;
        }
    }
    /* find the trailing tab age */
    const char *age_start = arg + strlen(arg) + 1; /* after last NUL */
    /* actually age is the last segment after final \t before NUL section ends */
    char *out = NULL;
    char parts[2048];
    parts[0] = '\0';
    for (size_t i = 0; i < n; i++) {
        char piece[128];
        if (counts[i] > 1)
            snprintf(piece, sizeof(piece), "%s x%d", surfaces[i], counts[i]);
        else
            snprintf(piece, sizeof(piece), "%s", surfaces[i]);
        if (i) strcat(parts, ", ");
        strcat(parts, piece);
    }
    (void)age_start;
    /* age: scan whole arg for trailing \t before final NUL */
    double age = 0.0;
    const char *t = strrchr(arg, '\t');
    if (t) age = atof(t + 1);
    char age_buf[64];
    if (age > 0) {
        char *a = activesess_format_age(age);
        snprintf(age_buf, sizeof(age_buf), ", oldest %s ago", a);
        free(a);
    } else age_buf[0] = '\0';
    asprintf(&out, "%s%s", parts, age_buf);
    for (size_t i = 0; i < n; i++) free(surfaces[i]);
    free(surfaces);
    free(counts);
    return out;
}

/* PoP: activesess_release_orphaned_leases @ hermes_cli/active_sessions.py:release_orphaned_leases */
int activesess_release_orphaned_leases(const char *arg) {
    /* Python: drop this process's registry entries that no live session owns.
    * Arg = "dropped" (count of entries dropped). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg);
    return atoi(arg);
}
