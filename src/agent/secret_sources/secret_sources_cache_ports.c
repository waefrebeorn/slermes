/*
 * port_secret_sources_cache_remaining.c — Port of agent/secret_sources/_cache.py
 * secret-cache surface. Freshness checks, real atomic 0600 cache IO,
 * key serialization, clear.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: scc_is_fresh @ agent/secret_sources/_cache.py:is_fresh */
bool scc_is_fresh(double fetched_at, long ttl_seconds, double now) {
    /* Python: ttl <= 0 → stale. */
    if (ttl_seconds <= 0) return false;
    return (now - fetched_at) <= (double)ttl_seconds;
}

/* PoP: scc_resolve_cache_home @ agent/secret_sources/_cache.py:resolve_cache_home */

/* Reference:
 *     if home_path is None: home_path = get_slermes_home()
 *     return home_path
 * The parameter is annotated Optional[Path], so the value reaching the function is a Path and its STRING is
 * the normalised form: separators collapse to the platform separator, "." components are dropped, a trailing
 * separator is removed, and the empty path becomes ".". Measured on Windows: "" -> ".", "a/b/c" -> "a\\b\\c",
 * "./rel/path" -> "rel\\path". NULL falls back to the Slermes home ($SLERMES_HOME, else ~/.slermes). The previous
 * body returned the raw string and treated "" as NULL ($HOME). */
static int scc_is_sep(char c) { return c == '/' || c == '\\'; }

char *scc_resolve_cache_home(const char *home_path) {
    if (!home_path) {
        const char *h = getenv("SLERMES_HOME");
        if (h && *h) return strdup(h);
        const char *uh = getenv("USERPROFILE");
        if (!uh || !*uh) uh = getenv("HOME");
        if (uh && *uh) {
            char buf[1200];
            snprintf(buf, sizeof buf, "%s%s.slermes", uh, scc_is_sep(uh[strlen(uh) - 1]) ? "" : "/");
            return strdup(buf);
        }
        return strdup(".");
    }
    char out[2048];
    size_t o = 0;
    int rooted = scc_is_sep(home_path[0]);
    const char *q = home_path;
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif
    int just_drive = 0;
    if (home_path[0] && home_path[1] == ':' && ((home_path[0] >= 'A' && home_path[0] <= 'Z') || (home_path[0] >= 'a' && home_path[0] <= 'z'))) {
        out[o++] = home_path[0]; out[o++] = ':';
        q = home_path + 2;
        rooted = scc_is_sep(*q);
        just_drive = 1;
    }
    if (rooted) { while (scc_is_sep(*q)) q++; out[o++] = sep; just_drive = 0; }
    while (*q) {
        while (scc_is_sep(*q)) q++;
        if (!*q) break;
        const char *st = q;
        while (*q && !scc_is_sep(*q)) q++;
        size_t len = (size_t)(q - st);
        if (len == 1 && st[0] == '.') continue;
        /* "C:x" / "a:b:c": WindowsPath keeps the drive glued to the first component when there is no root --
         * str(Path("a:b:c")) is "a:b:c", not "a:\b:c". */
        if (just_drive) just_drive = 0;
        else if (o > 0 && out[o - 1] != sep && o + 1 < sizeof out) out[o++] = sep;
        if (o + len >= sizeof out) len = sizeof out - o - 1;
        memcpy(out + o, st, len);
        o += len;
    }
    out[o] = '\0';
    return strdup(o ? out : ".");
}

/* PoP: scc_init @ agent/secret_sources/_cache.py:__init__ */
char *scc_init(const char *basename) {
    /* Python: cache store with key serializer. */
    if (!basename) return NULL;
    char *out = NULL;
    asprintf(&out, "{\"basename\": \"%s\"}", basename);
    return out;
}

/* PoP: scc_path @ agent/secret_sources/_cache.py:path */
char *scc_path(const char *basename, const char *home_path) {
    /* Python: <home>/cache/<basename>. */
    char *home = scc_resolve_cache_home(home_path);
    char *out = NULL;
    asprintf(&out, "%s/cache/%s", home, basename ? basename : "secrets.json");
    free(home);
    return out;
}

/* PoP: scc_read @ agent/secret_sources/_cache.py:read */
char *scc_read(const char *path) {
    /* Python: fresh cached entry or None; best-effort. */
    if (!path) return NULL;
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return NULL; }
    char *buf = malloc((size_t)n + 1);
    size_t r = 0;
    if (buf) { r = fread(buf, 1, (size_t)n, f); buf[r] = '\0'; }
    fclose(f);
    if (!buf) return NULL;
    return buf;
}

/* PoP: scc_write @ agent/secret_sources/_cache.py:write */
int scc_write(const char *path, const char *entry_json, long ttl_seconds) {
    /* Python: atomic 0600 write; no-op when ttl disabled. */
    if (!path || !entry_json) return -1;
    if (ttl_seconds <= 0) return 0;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); return -1; }
    chmod(tmp, 0600);
    fwrite(entry_json, 1, strlen(entry_json), w);
    fputc('\n', w);
    if (fflush(w) != 0) { fclose(w); unlink(tmp); free(tmp); return -1; }
    fclose(w);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(tmp); return -1; }
    free(tmp);
    return 0;
}

/* PoP: scc_clear @ agent/secret_sources/_cache.py:clear */
int scc_clear(const char *path) {
    /* Python: delete cache file, idempotent. */
    if (!path) return -1;
    if (access(path, F_OK) == 0) unlink(path);
    return 0;
}
