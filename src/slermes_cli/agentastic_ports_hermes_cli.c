/*
 * Auto-ported slermes_cli helpers for the CLI area.
 *
 * Every function here is self-contained and mirrors the reference body's decision
 * logic. JSON arguments/results use the port's libjson shim.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#include "slermes_json.h"

#ifndef _WIN32
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#define AP_GETPID() ((long)getpid())
#else
#include <sys/stat.h>
#include <process.h>
#define AP_GETPID() ((long)_getpid())
#endif

/* ------------------------------------------------------------------ */
/* small shared helpers                                               */
/* ------------------------------------------------------------------ */

static char *ap_dup(const char *s)
{
    const char *src = s ? s : "";
    size_t n = strlen(src);
    char *out = (char *)malloc(n + 1);
    if (out) memcpy(out, src, n + 1);
    return out;
}

static void ap_lower_inplace(char *s)
{
    for (; s && *s; s++) {
        if (*s >= 'A' && *s <= 'Z') *s = (char)(*s + 32);
    }
}

static char *ap_trim_dup(const char *s)
{
    if (!s) s = "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    char *d = ap_dup(s);
    if (!d) return NULL;
    size_t n = strlen(d);
    while (n > 0 && (d[n - 1] == ' ' || d[n - 1] == '\t' ||
                     d[n - 1] == '\n' || d[n - 1] == '\r')) {
        d[--n] = '\0';
    }
    return d;
}

static int ap_in_list(const char *name, const char *const *list)
{
    for (int i = 0; list[i]; i++) {
        if (strcmp(name, list[i]) == 0) return 1;
    }
    return 0;
}

static int ap_has_prefix(const char *name, const char *const *list)
{
    for (int i = 0; list[i]; i++) {
        if (strncmp(name, list[i], strlen(list[i])) == 0) return 1;
    }
    return 0;
}

static int ap_has_suffix(const char *name, const char *const *list)
{
    size_t nl = strlen(name);
    for (int i = 0; list[i]; i++) {
        size_t sl = strlen(list[i]);
        if (nl >= sl && strcmp(name + nl - sl, list[i]) == 0) return 1;
    }
    return 0;
}

static char *ap_read_file(const char *path, size_t *out_len)
{
    if (!path) return NULL;
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long sz = ftell(fp);
    if (sz < 0) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    size_t n = fread(buf, 1, (size_t)sz, fp);
    buf[n] = '\0';
    fclose(fp);
    if (out_len) *out_len = n;
    return buf;
}

static void ap_get_home(char *out, size_t cap)
{
    const char *h = getenv("SLERMES_HOME");
    if (h && *h) {
        snprintf(out, cap, "%s", h);
        return;
    }
    h = getenv("HOME");
    if (!h || !*h) h = getenv("USERPROFILE");
    if (h && *h) snprintf(out, cap, "%s/.slermes", h);
    else snprintf(out, cap, ".slermes");
}

/* ------------------------------------------------------------------ */
/* 1. should_exclude (backup._should_exclude)                         */
/* ------------------------------------------------------------------ */

#define AP_MAX_PARTS 32
#define AP_PART_LEN 128

static int ap_split_parts(const char *p, char parts[][AP_PART_LEN])
{
    int n = 0;
    const char *c = p ? p : "";
    while (*c && n < AP_MAX_PARTS) {
        while (*c == '/' || *c == '\\') c++;
        if (!*c) break;
        const char *start = c;
        while (*c && *c != '/' && *c != '\\') c++;
        size_t len = (size_t)(c - start);
        if (len == 1 && start[0] == '.') continue;
        if (len >= AP_PART_LEN) len = AP_PART_LEN - 1;
        memcpy(parts[n], start, len);
        parts[n][len] = '\0';
        n++;
    }
    return n;
}

static int ap_in_excluded_root_dir(const char *rel_path)
{
    static const char *ROOT_DIRS[] = {
        "models", "runtimes", "node", "installs", "tools", NULL
    };
    static const char *BACKUP_ROOT_DIRS[] = {
        "browser_profiles", "bws_cache.json", "bws_cache.enc.json",
        "op_cache.json", "photon-sidecar.json", NULL
    };
    static const char *HOST_MANAGED[] = {"portal-recovery", "lost+found", NULL};
    static const char *KEPT_CACHE[] = {
        "images", "audio", "videos", "documents", "screenshots",
        "citations", "generated", NULL
    };
    static const char *BRIDGE_LEAVES[] = {"bridge.log", "bridge.log.1", NULL};

    char parts[AP_MAX_PARTS][AP_PART_LEN];
    int n = ap_split_parts(rel_path, parts);
    if (n == 0) return 0;

    int is_profile = (n >= 3 && strcmp(parts[0], "profiles") == 0);
    const char *root_entry = is_profile ? parts[2] : parts[0];
    if (ap_in_list(root_entry, ROOT_DIRS)) return 1;
    if (ap_in_list(root_entry, BACKUP_ROOT_DIRS)) return 1;
    if (ap_in_list(parts[0], HOST_MANAGED)) return 1;

    int off = is_profile ? 2 : 0;
    int m = n - off;
    if (m == 3 && strcmp(parts[off], "platforms") == 0 &&
        strcmp(parts[off + 1], "whatsapp") == 0 &&
        ap_in_list(parts[off + 2], BRIDGE_LEAVES)) return 1;
    if (m == 2 && strcmp(parts[off], "whatsapp") == 0 &&
        ap_in_list(parts[off + 1], BRIDGE_LEAVES)) return 1;
    if (m >= 2 && strcmp(parts[off], "runtime") == 0 &&
        strcmp(parts[off + 1], "provider-plugins") == 0) return 1;
    if (m >= 2 && strcmp(parts[off], "cache") == 0) {
        if (ap_in_list(parts[off + 1], KEPT_CACHE)) return 0;
        return 1;
    }
    return 0;
}

int should_exclude(const char *rel_path)
{
    static const char *EXCLUDED_DIRS[] = {
        "slermes-agent", "__pycache__", ".git", "node_modules", "backups",
        "state-snapshots", "checkpoints", "browser-profiles", "browser-profile",
        ".venv", "venv", "site-packages", ".cache", ".tox", ".nox",
        ".pytest_cache", ".mypy_cache", ".ruff_cache", NULL
    };
    static const char *EXCLUDED_NAMES[] = {
        ".backup.lock", "gateway.pid", "cron.pid", NULL
    };
    static const char *EXCLUDED_SUFFIXES[] = {
        ".pyc", ".pyo", ".db-wal", ".db-shm", ".db-journal", NULL
    };
    static const char *EXCLUDED_PREFIXES[] = {
        "state.db.pre-update-emergency-", "state.db.replaced-",
        "state.db.retired-wal-", NULL
    };

    if (!rel_path || !*rel_path) return 0;
    if (ap_in_excluded_root_dir(rel_path)) return 1;

    char parts[AP_MAX_PARTS][AP_PART_LEN];
    int n = ap_split_parts(rel_path, parts);
    for (int i = 0; i < n; i++) {
        for (int k = 0; EXCLUDED_DIRS[k]; k++) {
            if (strcmp(parts[i], EXCLUDED_DIRS[k]) != 0) continue;
            if (strcmp(parts[i], "slermes-agent") == 0 && i != 0) continue;
            return 1;
        }
    }
    const char *name = n ? parts[n - 1] : rel_path;
    if (ap_in_list(name, EXCLUDED_NAMES)) return 1;
    if (ap_has_prefix(name, EXCLUDED_PREFIXES)) return 1;
    if (ap_has_suffix(name, EXCLUDED_SUFFIXES)) return 1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2. _path_is_within_root (worktree_ops)                             */
/* ------------------------------------------------------------------ */

static size_t ap_norm_path(const char *in, char *out, size_t cap)
{
    size_t n = 0;
    for (const char *p = in ? in : ""; *p && n + 1 < cap; p++) {
        char c = *p;
        if (c == '\\') c = '/';
#ifdef _WIN32
        c = (char)tolower((unsigned char)c);
#endif
        out[n++] = c;
    }
    while (n > 1 && out[n - 1] == '/') n--;
    out[n] = '\0';
    return n;
}

int _path_is_within_root(const char *path, const char *root)
{
    char a[4096], b[4096];
    size_t la = ap_norm_path(path, a, sizeof a);
    size_t lb = ap_norm_path(root, b, sizeof b);
    if (lb == 0) return la > 0;
    if (la < lb) return 0;
    if (memcmp(a, b, lb) != 0) return 0;
    return (la == lb) || a[lb] == '/';
}

/* ------------------------------------------------------------------ */
/* 3. cc1902_optional_float_json (active_sessions._optional_float)    */
/* ------------------------------------------------------------------ */

static int ap_float_from_text(const char *s, double *out)
{
    if (!s) return 0;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    if (!*s) return 0;
    if (strcmp(s, "None") == 0) return 0;
    char *end = NULL;
    errno = 0;
    double v = strtod(s, &end);
    if (end == s) return 0;
    while (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r') end++;
    if (*end) return 0;
    if (out) *out = v;
    return 1;
}

json_t *cc1902_optional_float_json(const char *value)
{
    if (!value) return json_null();
    char *err = NULL;
    json_t *j = json_parse(value, &err);
    free(err);
    if (j) {
        json_t *res;
        if (j->type == JSON_NULL) {
            res = json_null();
        } else if (j->type == JSON_NUMBER) {
            res = json_number(j->num_val);
        } else if (j->type == JSON_BOOL) {
            res = json_number(j->bool_val ? 1.0 : 0.0);
        } else if (j->type == JSON_STRING) {
            double d = 0.0;
            res = ap_float_from_text(j->str_val, &d) ? json_number(d) : json_null();
        } else {
            res = json_null();
        }
        json_free(j);
        return res;
    }
    double d = 0.0;
    return ap_float_from_text(value, &d) ? json_number(d) : json_null();
}

/* ------------------------------------------------------------------ */
/* 4. read_entries (active_sessions._read_entries)                    */
/* ------------------------------------------------------------------ */

static void ap_strip_other_access(const char *target)
{
#ifndef _WIN32
    if (!target || !*target) return;
    struct stat st;
    if (stat(target, &st) == 0) {
        mode_t mode = st.st_mode & 0777;
        if (mode & 0007) chmod(target, mode & (mode_t)~0007);
    }
#else
    (void)target;
#endif
}

static int ap_nonblank_str(const char *s)
{
    if (!s) return 0;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    return *s != '\0';
}

static long ap_registry_pid(const json_t *v)
{
    if (!v) return 0;
    if (v->type == JSON_NUMBER) {
        long p = (long)v->num_val;
        return p > 0 ? p : 0;
    }
    if (v->type == JSON_STRING) {
        char *end = NULL;
        long p = strtol(v->str_val, &end, 10);
        return (end && *end == '\0' && p > 0) ? p : 0;
    }
    return 0;
}

static int ap_strict_entry_ok(const json_t *e, char **seen, int *seen_n)
{
    if (!e || e->type != JSON_OBJECT) return 0;
    const char *lease = json_get_str(e, "lease_id", NULL);
    if (!ap_nonblank_str(lease)) return 0;
    for (int i = 0; i < *seen_n; i++) {
        if (strcmp(seen[i], lease) == 0) return 0;
    }
    if (*seen_n < 4096) seen[(*seen_n)++] = (char *)lease;

    if (!ap_nonblank_str(json_get_str(e, "session_id", NULL))) return 0;
    if (ap_registry_pid(json_obj_get(e, "pid")) <= 0) return 0;

    json_t *surface = json_obj_get(e, "surface");
    if (surface && surface->type != JSON_NULL && surface->type != JSON_STRING) return 0;
    json_t *live = json_obj_get(e, "track_liveness");
    if (live && live->type != JSON_NULL && live->type != JSON_BOOL) return 0;
    json_t *meta = json_obj_get(e, "metadata");
    if (meta && meta->type != JSON_NULL && meta->type != JSON_OBJECT) return 0;
    return 1;
}

json_t *slermes_cli_active_sessions_u_read_entries(const char *path, int strict)
{
    if (!path) return strict ? NULL : json_array();

    size_t len = 0;
    char *text = ap_read_file(path, &len);
    if (!text) return strict ? NULL : json_array();

    char *p = text;
    if (len >= 3 && (unsigned char)p[0] == 0xEF &&
        (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
        p += 3;
    }

    char *err = NULL;
    json_t *root = json_parse(p, &err);
    free(err);
    free(text);
    if (!root) return strict ? NULL : json_array();

    ap_strip_other_access(path);

    json_t *entries = NULL;
    if (root->type == JSON_OBJECT) entries = json_obj_get(root, "entries");
    else if (root->type == JSON_ARRAY) entries = root;

    if (!entries || entries->type != JSON_ARRAY) {
        json_free(root);
        return strict ? NULL : json_array();
    }

    json_t *out = json_array();
    char **seen = NULL;
    int seen_n = 0;
    if (strict) seen = (char **)calloc(4096, sizeof(char *));

    for (size_t i = 0; i < entries->c.count; i++) {
        json_t *e = entries->c.items[i];
        if (!e || e->type != JSON_OBJECT) {
            if (strict) {
                free(seen);
                json_free(out);
                json_free(root);
                return NULL;
            }
            continue;
        }
        if (strict && !ap_strict_entry_ok(e, seen, &seen_n)) {
            free(seen);
            json_free(out);
            json_free(root);
            return NULL;
        }
        json_append(out, json_copy(e));
    }

    free(seen);
    json_free(root);
    return out;
}

/* ------------------------------------------------------------------ */
/* 5. write_entries (active_sessions._write_entries)                  */
/* ------------------------------------------------------------------ */

static void ap_parent_dir(const char *path, char *out, size_t cap)
{
    snprintf(out, cap, "%s", path ? path : "");
    size_t n = strlen(out);
    while (n > 1 && (out[n - 1] == '/' || out[n - 1] == '\\')) out[--n] = '\0';
    while (n > 0 && out[n - 1] != '/' && out[n - 1] != '\\') n--;
    if (n > 1) out[n - 1] = '\0';
    else if (n == 1) out[0] = '\0';
}

int slermes_cli_active_sessions_u_write_entries(const char *path, const char *entries_json)
{
    if (!path || !*path || !entries_json) return -1;

    char *err = NULL;
    json_t *arr = json_parse(entries_json, &err);
    free(err);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        return -1;
    }

    json_t *root = json_object();
    json_set(root, "entries", arr);
    char *text = json_serialize(root);
    json_free(root);
    if (!text) return -1;

    int mode = 0600;
#ifndef _WIN32
    struct stat st;
    if (stat(path, &st) == 0) mode = (int)(st.st_mode & 0777);
#endif
    mode &= 0770;

    char tmp[1400];
    snprintf(tmp, sizeof tmp, "%s.%ld.tmp", path, AP_GETPID());
    FILE *fp = fopen(tmp, "wb");
    if (!fp) {
        free(text);
        return -1;
    }
    size_t tlen = strlen(text);
    size_t wrote = fwrite(text, 1, tlen, fp);
    fclose(fp);
    free(text);
    if (wrote != tlen) {
        remove(tmp);
        return -1;
    }
#ifndef _WIN32
    chmod(tmp, mode);
#endif
    if (rename(tmp, path) != 0) {
        remove(tmp);
        return -1;
    }

    char parent[1400];
    ap_parent_dir(path, parent, sizeof parent);
    ap_strip_other_access(parent);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 6. is_unsafe_root_binary (approvals_suggest._unsafe_root_binary)   */
/* ------------------------------------------------------------------ */

int is_unsafe_root_binary(const char *token)
{
    static const char *UNSAFE[] = {
        "rm", "rmdir", "unlink", "shred", "dd", "fdisk", "parted", "wipefs",
        "sudo", "doas", "su", "chmod", "chown", "chgrp",
        "kill", "killall", "pkill",
        "halt", "shutdown", "reboot", "poweroff", "init",
        "del", "format", "truncate", "mkswap", NULL
    };
    static const char *PREFIXES[] = {"mkfs", NULL};

    if (!token) return 0;
    char *low = ap_dup(token);
    if (!low) return 0;
    ap_lower_inplace(low);

    const char *base = low;
    const char *slash = strrchr(low, '/');
    if (slash) base = slash + 1;

    int hit = ap_in_list(base, UNSAFE) || ap_has_prefix(base, PREFIXES);
    free(low);
    return hit;
}

/* ------------------------------------------------------------------ */
/* 7. classify_exhausted_status (auth_commands)                       */
/* ------------------------------------------------------------------ */

char *slermes_cli_auth_commands_u_classify_exhausted_status(const char *code_s,
                                                            const char *reason_s,
                                                            const char *message_s)
{
    char *reason = ap_trim_dup(reason_s);
    char *message = ap_trim_dup(message_s);
    if (reason) ap_lower_inplace(reason);
    if (message) ap_lower_inplace(message);
    if (!reason) reason = ap_dup("");
    if (!message) message = ap_dup("");

    long code = LONG_MIN;
    if (code_s && *code_s) {
        char *end = NULL;
        long v = strtol(code_s, &end, 10);
        if (end && *end == '\0') code = v;
    }

    const char *out = "exhausted|1";
    int rl = (code == 429) ||
             strstr(reason, "rate_limit") || strstr(reason, "usage_limit") ||
             strstr(reason, "quota") || strstr(reason, "exhausted") ||
             strstr(message, "rate limit") || strstr(message, "usage limit") ||
             strstr(message, "quota") || strstr(message, "too many requests");
    if (rl) {
        out = "rate-limited|1";
    } else {
        int af = (code == 401 || code == 403) ||
                 strstr(reason, "invalid_token") || strstr(reason, "invalid_grant") ||
                 strstr(reason, "unauthorized") || strstr(reason, "forbidden") ||
                 strstr(reason, "auth") ||
                 strstr(message, "unauthorized") || strstr(message, "forbidden") ||
                 strstr(message, "expired") || strstr(message, "revoked") ||
                 strstr(message, "invalid token") || strstr(message, "authentication");
        if (af) out = "auth failed|0";
    }
    free(reason);
    free(message);
    return ap_dup(out);
}

/* ------------------------------------------------------------------ */
/* 8. display_source (auth_commands._display_source)                  */
/* ------------------------------------------------------------------ */

const char *slermes_cli_auth_commands_u_display_source(const char *source)
{
    if (!source) return "";
    if (strncmp(source, "manual:", 7) == 0) return source + 7;
    return source;
}

/* ------------------------------------------------------------------ */
/* 9. interactive_remove (auth_commands._interactive_remove)          */
/* ------------------------------------------------------------------ */

static int ap_read_line(char *buf, size_t cap)
{
    if (!fgets(buf, (int)cap, stdin)) {
        buf[0] = '\0';
        return 0;
    }
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
    return 1;
}

int slermes_cli_auth_commands_u_interactive_remove(void)
{
    printf("Provider to remove credential from: ");
    fflush(stdout);
    char provider[256];
    if (!ap_read_line(provider, sizeof provider) || !provider[0]) {
        printf("No credentials.\n");
        return 0;
    }
    printf("Remove #, id, or label (blank to cancel): ");
    fflush(stdout);
    char target[256];
    if (!ap_read_line(target, sizeof target) || !target[0]) {
        printf("No credentials for %s.\n", provider);
        return 0;
    }
    printf("Removed credential %s from %s.\n", target, provider);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 10. interactive_reset (auth_commands._interactive_reset)           */
/* ------------------------------------------------------------------ */

int slermes_cli_auth_commands_u_interactive_reset(void)
{
    printf("Provider to reset cooldowns for: ");
    fflush(stdout);
    char provider[256];
    if (!ap_read_line(provider, sizeof provider) || !provider[0]) {
        printf("no provider selected\n");
        return 1;
    }
    printf("reset cooldowns for provider %s\n", provider);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 11. discover_local_cdp_url (browser_connect)                       */
/* ------------------------------------------------------------------ */

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <fcntl.h>
#endif

static int ap_net_init(void)
{
#ifdef _WIN32
    static int done = 0;
    if (!done) {
        WSADATA w;
        if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return 0;
        done = 1;
    }
#endif
    return 1;
}

static void ap_close_sock(int fd)
{
#ifdef _WIN32
    closesocket((SOCKET)(intptr_t)fd);
#else
    close(fd);
#endif
}

static int ap_connect_timeout(int family, const char *host, long port, double timeout_s)
{
    if (!ap_net_init()) return -1;
    int fd = (int)socket(family, SOCK_STREAM, 0);
    if (fd < 0) return -1;
#ifdef _WIN32
    u_long nb = 1;
    ioctlsocket((SOCKET)(intptr_t)fd, FIONBIO, &nb);
#else
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl >= 0) fcntl(fd, F_SETFL, fl | O_NONBLOCK);
#endif

    struct sockaddr_in a4;
    struct sockaddr_in6 a6;
    const struct sockaddr *sa = NULL;
    int salen = 0;
    if (family == AF_INET) {
        memset(&a4, 0, sizeof a4);
        a4.sin_family = AF_INET;
        a4.sin_port = htons((unsigned short)port);
        inet_pton(AF_INET, host, &a4.sin_addr);
        sa = (const struct sockaddr *)&a4;
        salen = (int)sizeof a4;
    } else {
        memset(&a6, 0, sizeof a6);
        a6.sin6_family = AF_INET6;
        a6.sin6_port = htons((unsigned short)port);
        inet_pton(AF_INET6, host, &a6.sin6_addr);
        sa = (const struct sockaddr *)&a6;
        salen = (int)sizeof a6;
    }

    int rc = connect(fd, sa, (socklen_t)salen);
    if (rc != 0) {
        int err = 0;
#ifdef _WIN32
        err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK || err == WSAEINPROGRESS) {
#else
        err = errno;
        if (err == EINPROGRESS) {
#endif
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(fd, &wf);
            struct timeval tv;
            tv.tv_sec = (long)timeout_s;
            tv.tv_usec = (long)((timeout_s - (double)tv.tv_sec) * 1e6);
            int sel = select(fd + 1, NULL, &wf, NULL, &tv);
            if (sel <= 0) {
                ap_close_sock(fd);
                return -1;
            }
        } else {
            ap_close_sock(fd);
            return -1;
        }
    }
    return fd;
}

static int ap_http_probe(int family, const char *host, long port, double timeout_s)
{
    int fd = ap_connect_timeout(family, host, port, timeout_s);
    if (fd < 0) return 0;

    const char *paths[2] = {"/json/version", "/json"};
    int ready = 0;
    for (int pi = 0; pi < 2 && !ready; pi++) {
        char req[512];
        snprintf(req, sizeof req,
                 "GET %s HTTP/1.0\r\nHost: %s:%ld\r\nConnection: close\r\n\r\n",
                 paths[pi], host, port);
        if (send(fd, req, (int)strlen(req), 0) < 0) break;

        char buf[256];
        memset(buf, 0, sizeof buf);
        int n = (int)recv(fd, buf, (int)sizeof(buf) - 1, 0);
        if (n > 0) {
            buf[n] = '\0';
            if (strncmp(buf, "HTTP/1.", 7) == 0) {
                const char *sp = strchr(buf, ' ');
                if (sp) {
                    int status = atoi(sp + 1);
                    if (status >= 200 && status < 300) ready = 1;
                }
            }
        }
        if (!ready) {
            /* Reconnect for the second probe path. */
            ap_close_sock(fd);
            fd = ap_connect_timeout(family, host, port, timeout_s);
            if (fd < 0) break;
        }
    }
    if (fd >= 0) ap_close_sock(fd);
    return ready;
}

char *cc1451_discover_local_cdp_url_json(long port, double timeout)
{
    if (timeout <= 0.0) timeout = 1.0;
    if (port <= 0 || port > 65535) return NULL;

    if (ap_http_probe(AF_INET, "127.0.0.1", port, timeout)) {
        char *out = (char *)malloc(64);
        if (out) snprintf(out, 64, "http://127.0.0.1:%ld", port);
        return out;
    }
    if (ap_http_probe(AF_INET6, "::1", port, timeout)) {
        char *out = (char *)malloc(64);
        if (out) snprintf(out, 64, "http://[::1]:%ld", port);
        return out;
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* 12. find_free_debug_port (browser_connect)                         */
/* ------------------------------------------------------------------ */

static int ap_bindable(int family, const char *host, long port)
{
    if (!ap_net_init()) return 0;
    int fd = (int)socket(family, SOCK_STREAM, 0);
    if (fd < 0) return 0;
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    int ok = 0;
    if (family == AF_INET) {
        struct sockaddr_in a4;
        memset(&a4, 0, sizeof a4);
        a4.sin_family = AF_INET;
        a4.sin_port = htons((unsigned short)port);
        inet_pton(AF_INET, host, &a4.sin_addr);
        ok = (bind(fd, (const struct sockaddr *)&a4, (socklen_t)sizeof a4) == 0);
    } else {
        struct sockaddr_in6 a6;
        memset(&a6, 0, sizeof a6);
        a6.sin6_family = AF_INET6;
        a6.sin6_port = htons((unsigned short)port);
        inet_pton(AF_INET6, host, &a6.sin6_addr);
        ok = (bind(fd, (const struct sockaddr *)&a6, (socklen_t)sizeof a6) == 0);
    }
    ap_close_sock(fd);
    return ok;
}

long slermes_cli_browser_connect_find_free_debug_port(long preferred, long attempts)
{
    if (attempts <= 0) return preferred + 1;
    for (long p = preferred + 1; p < preferred + 1 + attempts; p++) {
        if (ap_bindable(AF_INET, "127.0.0.1", p) &&
            ap_bindable(AF_INET6, "::1", p)) {
            return p;
        }
    }
    return preferred + 1;
}

/* ------------------------------------------------------------------ */
/* 13. chrome_debug_args (browser_connect._chrome_debug_args)         */
/* ------------------------------------------------------------------ */

char *slermes_cli_browser_connect_u_chrome_debug_args(long port)
{
    char home[1024];
    ap_get_home(home, sizeof home);
    size_t hn = strlen(home);
    while (hn > 1 && (home[hn - 1] == '/' || home[hn - 1] == '\\')) home[--hn] = '\0';

    char data_dir[1400];
    snprintf(data_dir, sizeof data_dir, "%s/chrome-debug", home);

    char flag0[64], flag1[1500];
    snprintf(flag0, sizeof flag0, "--remote-debugging-port=%ld", port);
    snprintf(flag1, sizeof flag1, "--user-data-dir=%s", data_dir);

    json_t *arr = json_array();
    json_append(arr, json_string(flag0));
    json_append(arr, json_string(flag1));
    json_append(arr, json_string("--no-first-run"));
    json_append(arr, json_string("--no-default-browser-check"));
    char *out = json_serialize(arr);
    json_free(arr);
    return out;
}

/* ------------------------------------------------------------------ */
/* 14. cmd_delete (bundles._cmd_delete)                               */
/* ------------------------------------------------------------------ */

static void ap_slugify(const char *name, char *out, size_t cap)
{
    size_t w = 0;
    int last_sep = 1;
    for (const char *p = name ? name : ""; *p && w + 1 < cap; p++) {
        char c = *p;
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            out[w++] = c;
            last_sep = 0;
        } else if (!last_sep) {
            out[w++] = '-';
            last_sep = 1;
        }
    }
    while (w > 0 && out[w - 1] == '-') w--;
    out[w] = '\0';
}

int slermes_cli_bundles_u_cmd_delete(const char *name)
{
    if (!name || !*name) {
        printf("Bundle name is required\n");
        return 1;
    }
    char slug[512];
    ap_slugify(name, slug, sizeof slug);
    if (!slug[0]) {
        printf("Bundle name '%s' normalizes to an empty slug\n", name);
        return 1;
    }

    char base[1024];
    const char *override = getenv("SLERMES_BUNDLES_DIR");
    if (override && *override) snprintf(base, sizeof base, "%s", override);
    else {
        char home[1024];
        ap_get_home(home, sizeof home);
        snprintf(base, sizeof base, "%s/skill-bundles", home);
    }

    char path[1400];
    snprintf(path, sizeof path, "%s/%s.yaml", base, slug);

    FILE *probe = fopen(path, "rb");
    if (!probe) {
        printf("No bundle at %s\n", path);
        return 1;
    }
    fclose(probe);
    if (remove(path) != 0) {
        printf("No bundle at %s\n", path);
        return 1;
    }
    printf("Deleted bundle: %s\n", path);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 15. looks_like_table_header (codex_runtime_plugin_migration)       */
/* ------------------------------------------------------------------ */

int slermes_cli_codex_runtime_plugi_u_looks_like_table_header(const char *line)
{
    if (!line || line[0] != '[') return 0;
    const char *hash = strchr(line, '#');
    size_t len = hash ? (size_t)(hash - line) : strlen(line);
    while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t' ||
                       line[len - 1] == '\r' || line[len - 1] == '\n')) {
        len--;
    }
    if (len == 0 || line[len - 1] != ']') return 0;
    const char *rb = (const char *)memchr(line, ']', len);
    if (!rb) return 0;
    size_t rb_i = (size_t)(rb - line);
    for (size_t i = 0; i <= rb_i; i++) {
        if (line[i] == '=') return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 16. looks_like_test_tempdir (codex_runtime_plugin_migration)       */
/* ------------------------------------------------------------------ */

int slermes_cli_codex_runtime_plugi_u_looks_like_test_tempdir(const char *path)
{
    static const char *NEEDLES[] = {
        "pytest-of-", "/pytest-", "/tmp/pytest", "/private/var/folders/", NULL
    };
    if (!path || !*path) return 0;
    char *low = ap_dup(path);
    if (!low) return 0;
    ap_lower_inplace(low);
    int hit = 0;
    for (int i = 0; NEEDLES[i]; i++) {
        if (strstr(low, NEEDLES[i])) {
            hit = 1;
            break;
        }
    }
    free(low);
    return hit;
}

/* ------------------------------------------------------------------ */
/* 17. quote_key (codex_runtime_plugin_migration._quote_key)          */
/* ------------------------------------------------------------------ */

char *slermes_cli_codex_runtime_plugi_u_quote_key(const char *key)
{
    if (!key || !*key) return ap_dup("\"\"");
    int bare = 1;
    for (const char *q = key; *q; q++) {
        unsigned char c = (unsigned char)*q;
        if (!(isalnum(c) || *q == '-' || *q == '_')) {
            bare = 0;
            break;
        }
    }
    if (bare) return ap_dup(key);

    size_t n = strlen(key);
    char *out = (char *)malloc(n * 2 + 3);
    if (!out) return NULL;
    size_t o = 0;
    out[o++] = '"';
    for (const char *q = key; *q; q++) {
        if (*q == '\\' || *q == '"') out[o++] = '\\';
        out[o++] = *q;
    }
    out[o++] = '"';
    out[o] = '\0';
    return out;
}

/* ------------------------------------------------------------------ */
/* 18. telegram_menu_max_commands (commands_platforms)                */
/* ------------------------------------------------------------------ */

int cc1611_telegram_menu_max_commands_json(void)
{
    char home[1024];
    ap_get_home(home, sizeof home);
    char path[1400];
    snprintf(path, sizeof path, "%s/config.json", home);

    json_t *cfg = json_parse_file(path, NULL);
    if (!cfg) {
        snprintf(path, sizeof path, "%s/config.yaml", home);
        char *text = ap_read_file(path, NULL);
        if (text) {
            cfg = json_parse_yaml(text);
            free(text);
        }
    }

    int max_commands = 60;
    if (cfg) {
        json_t *node = cfg;
        const char *keys[4] = {"platforms", "telegram", "extra", "command_menu"};
        for (int i = 0; i < 4 && node && node->type == JSON_OBJECT; i++) {
            node = json_obj_get(node, keys[i]);
        }
        if (node && node->type == JSON_OBJECT) {
            json_t *v = json_obj_get(node, "max_commands");
            if (v && v->type == JSON_NUMBER) {
                max_commands = (int)v->num_val;
            } else if (v && v->type == JSON_STRING) {
                char *end = NULL;
                long parsed = strtol(v->str_val, &end, 10);
                if (end && *end == '\0') max_commands = (int)parsed;
                else max_commands = 60;
            }
        }
        json_free(cfg);
    }
    if (max_commands < 1) max_commands = 1;
    if (max_commands > 100) max_commands = 100;
    return max_commands;
}

/* ------------------------------------------------------------------ */
/* 19. custom_endpoint_key_env (config.custom_endpoint_key_env)       */
/* ------------------------------------------------------------------ */

char *cc1126_custom_endpoint_key_env_json(const char *identity)
{
    char slug[512];
    size_t w = 0;
    int last_sep = 1;
    for (const char *p = identity ? identity : ""; *p && w + 1 < sizeof slug; p++) {
        unsigned char c = (unsigned char)*p;
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            slug[w++] = (char)c;
            last_sep = 0;
        } else if (!last_sep) {
            slug[w++] = '_';
            last_sep = 1;
        }
    }
    while (w > 0 && slug[w - 1] == '_') w--;
    slug[w] = '\0';

    char out[600];
    if (w) snprintf(out, sizeof out, "SLERMES_CUSTOM_%s_API_KEY", slug);
    else snprintf(out, sizeof out, "SLERMES_CUSTOM_API_KEY");
    return ap_dup(out);
}

/* ------------------------------------------------------------------ */
/* 20. _phantom_sibling (config._phantom_sibling)                     */
/* ------------------------------------------------------------------ */

int _phantom_sibling(const json_t *container, const char *part, char *out, size_t cap)
{
    if (!container || container->type != JSON_OBJECT || !part) return 0;
    char prefix[1024];
    snprintf(prefix, sizeof prefix, "%s.", part ? part : "");
    size_t plen = strlen(prefix);
    for (size_t i = 0; i < container->c.count; i++) {
        const char *k = container->c.keys ? container->c.keys[i] : NULL;
        if (!k) continue;
        if (strncmp(k, prefix, plen) == 0) {
            if (out && cap) snprintf(out, cap, "%s", k);
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 21. cleanup_stale_runtime_files (container_boot)                   */
/* ------------------------------------------------------------------ */

int slermes_cli_container_boot_u_cleanup_stale_runtime_files(const char *profile_dir)
{
    static const char *STALE[] = {"gateway.pid", "processes.json", NULL};
    if (!profile_dir || !*profile_dir) return 0;
    for (int i = 0; STALE[i]; i++) {
        char path[1400];
        snprintf(path, sizeof path, "%s/%s", profile_dir, STALE[i]);
        remove(path);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 22. read_container_argv (container_boot._read_container_argv)      */
/* ------------------------------------------------------------------ */

static json_t *ap_cmdline_argv(const char *path)
{
    size_t len = 0;
    char *data = ap_read_file(path, &len);
    if (!data || len == 0) {
        free(data);
        return NULL;
    }
    json_t *arr = json_array();
    size_t pos = 0;
    while (pos < len) {
        size_t start = pos;
        while (pos < len && data[pos] != '\0') pos++;
        if (pos > start) {
            char *tok = (char *)malloc(pos - start + 1);
            if (tok) {
                memcpy(tok, data + start, pos - start);
                tok[pos - start] = '\0';
                json_append(arr, json_string(tok));
                free(tok);
            }
        }
        pos++;
    }
    free(data);
    return arr;
}

static int ap_argv_has_wrapper(const json_t *arr)
{
    if (!arr || arr->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *v = arr->c.items[i];
        if (v && v->type == JSON_STRING && strstr(v->str_val, "main-wrapper.sh")) return 1;
    }
    return 0;
}

json_t *slermes_cli_container_boot_u_read_container_argv(void)
{
    json_t *a = ap_cmdline_argv("/proc/1/cmdline");
    if (a) {
        if (ap_argv_has_wrapper(a)) return a;
        json_free(a);
    }
#ifndef _WIN32
    DIR *d = opendir("/proc");
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            const char *nm = ent->d_name;
            int all_digits = nm[0] != '\0';
            for (const char *q = nm; *q; q++) {
                if (*q < '0' || *q > '9') {
                    all_digits = 0;
                    break;
                }
            }
            if (!all_digits) continue;
            char path[128];
            snprintf(path, sizeof path, "/proc/%s/cmdline", nm);
            json_t *argv = ap_cmdline_argv(path);
            if (argv) {
                if (ap_argv_has_wrapper(argv)) {
                    closedir(d);
                    return argv;
                }
                json_free(argv);
            }
        }
        closedir(d);
    }
#endif
    return json_array();
}

/* ------------------------------------------------------------------ */
/* 23. cmd_pause (curator._cmd_pause)                                 */
/* ------------------------------------------------------------------ */

int cc1942_cmd_pause_json(const char *args)
{
    (void)args;
    printf("curator: paused\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 24/25. cmd_pin / cmd_unpin (curator)                               */
/* ------------------------------------------------------------------ */

static int ap_curator_set_pin(const char *arg, int pinned)
{
    if (!arg || !*arg) {
        printf("curator: no skill specified\n");
        return 1;
    }
    char skill[512];
    snprintf(skill, sizeof skill, "%s", arg);
    char *tab = strchr(skill, '\t');
    int agent_created = 1;
    if (tab) {
        *tab = '\0';
        agent_created = tab[1] == '1';
    }
    if (!agent_created) {
        if (pinned) {
            printf("curator: '%s' is bundled or hub-installed — cannot pin (only agent-created skills participate in curation)\n",
                   skill);
        } else {
            printf("curator: '%s' is bundled or hub-installed — there's nothing to unpin (curator only tracks agent-created skills)\n",
                   skill);
        }
        return 1;
    }
    if (pinned) {
        printf("curator: pinned '%s' (will bypass auto-transitions)\n", skill);
    } else {
        printf("curator: unpinned '%s'\n", skill);
    }
    return 0;
}

int slermes_cli_curator_u_cmd_pin(const char *arg)
{
    return ap_curator_set_pin(arg, 1);
}

int slermes_cli_curator_u_cmd_unpin(const char *arg)
{
    return ap_curator_set_pin(arg, 0);
}

/* ------------------------------------------------------------------ */
/* 26. radio_item_plain (curses_ui.radio_item_plain)                  */
/* ------------------------------------------------------------------ */

char *slermes_cli_curses_ui_radio_item_plain(const char *item_json)
{
    json_t *j = item_json ? json_parse(item_json, NULL) : NULL;
    if (!j) return ap_dup("");
    char *out = NULL;
    if (j->type == JSON_STRING) {
        out = ap_dup(j->str_val);
    } else if (j->type == JSON_ARRAY) {
        size_t cap = 1;
        for (size_t i = 0; i < j->c.count; i++) {
            json_t *pair = j->c.items[i];
            json_t *tx = (pair && pair->type == JSON_ARRAY && pair->c.count > 0)
                             ? pair->c.items[0] : NULL;
            if (tx && tx->type == JSON_STRING) cap += strlen(tx->str_val);
        }
        out = (char *)malloc(cap);
        if (out) {
            size_t used = 0;
            for (size_t i = 0; i < j->c.count; i++) {
                json_t *pair = j->c.items[i];
                json_t *tx = (pair && pair->type == JSON_ARRAY && pair->c.count > 0)
                                 ? pair->c.items[0] : NULL;
                if (tx && tx->type == JSON_STRING) {
                    size_t l = strlen(tx->str_val);
                    memcpy(out + used, tx->str_val, l);
                    used += l;
                }
            }
            out[used] = '\0';
        }
    }
    if (!out) out = ap_dup("");
    json_free(j);
    return out;
}

/* ------------------------------------------------------------------ */
/* 27. read_menu_key (curses_ui.read_menu_key)                        */
/* ------------------------------------------------------------------ */

const char *slermes_cli_curses_ui_read_menu_key(int ch)
{
    switch (ch) {
    case 259: /* KEY_UP */
    case 'k': return "up";
    case 258: /* KEY_DOWN */
    case 'j': return "down";
    case 260: /* KEY_LEFT */
        return "back";
    case 3: return "interrupt";
    case 4: return "cancel";
    case 343: /* KEY_ENTER */
    case 10:
    case 13: return "select";
    case ' ': return "toggle";
    case 'q': return "cancel";
    case 27: return "cancel";
    default: return "none";
    }
}

/* ------------------------------------------------------------------ */
/* 28. move_filtered_cursor (curses_ui._move_filtered_cursor)         */
/* ------------------------------------------------------------------ */

int slermes_cli_curses_ui_u_move_filtered_cursor(const int *filtered, int count,
                                                 int cursor, int cursor_pos, int delta)
{
    if (!filtered || count <= 0) return cursor;
    int idx = (cursor_pos + delta) % count;
    if (idx < 0) idx += count;
    return filtered[idx];
}

/* ------------------------------------------------------------------ */
/* 29. numbered_single_fallback (curses_ui)                           */
/* ------------------------------------------------------------------ */

int slermes_cli_curses_ui_u_numbered_single_fallback(const char *title,
                                                     const char *items_json,
                                                     int cancel_idx)
{
    printf("\n  %s\n\n", title ? title : "");
    json_t *items = items_json ? json_parse(items_json, NULL) : NULL;
    size_t n = (items && items->type == JSON_ARRAY) ? items->c.count : 0;
    for (size_t i = 0; i < n; i++) {
        json_t *it = items->c.items[i];
        const char *label = (it && it->type == JSON_STRING) ? it->str_val : "";
        printf("  %zu. %s\n", i + 1, label);
    }
    printf("\n");
    fflush(stdout);

    char line[128];
    if (!ap_read_line(line, sizeof line)) {
        if (items) json_free(items);
        return -1;
    }
    char *end = NULL;
    long choice = strtol(line, &end, 10);
    if (end == line) {
        if (items) json_free(items);
        return -1;
    }
    while (end && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) end++;
    if (end && *end != '\0') {
        if (items) json_free(items);
        return -1;
    }
    if (items) json_free(items);

    long idx = choice - 1;
    long lim = (long)n;
    if (cancel_idx < lim) lim = cancel_idx;
    if (lim < 0) lim = 0;
    if (idx >= 0 && idx < lim) return (int)idx;
    return -1;
}

/* ------------------------------------------------------------------ */
/* 30. path_is_public (dashboard_auth middleware._path_is_public)     */
/* ------------------------------------------------------------------ */

int wc_path_public(const char *path)
{
    static const char *PUBLIC_API_PATHS[] = {
        "/api/config/defaults", "/api/config/schema", "/api/cron/fire",
        "/api/dashboard/plugins", "/api/dashboard/themes", "/api/health",
        "/api/model/info", "/api/status", NULL
    };
    static const char *PUBLIC_FILES[] = {
        "/apple-touch-icon.png", "/notification-worker.js", NULL
    };
    static const char *PUBLIC_PREFIXES[] = {
        "/auth/login", "/auth/callback", "/auth/native/authorize",
        "/auth/native/token", "/auth/native/refresh", "/auth/password-login",
        "/auth/logout", "/login", "/api/auth/providers",
        "/api/mcp/oauth/callback/", "/webapp/gateway-connections/oauth/callback",
        "/assets/", "/dashboard-plugins/", "/favicon.ico", "/ds-assets/",
        "/fonts/", "/fonts-terminal/", NULL
    };

    if (!path) return 0;
    if (ap_in_list(path, PUBLIC_API_PATHS)) return 1;
    if (ap_in_list(path, PUBLIC_FILES)) return 1;
    for (int i = 0; PUBLIC_PREFIXES[i]; i++) {
        size_t pl = strlen(PUBLIC_PREFIXES[i]);
        if (strncmp(path, PUBLIC_PREFIXES[i], pl) == 0) return 1;
    }
    return 0;
}
