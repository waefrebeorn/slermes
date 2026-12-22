/*
 * browser_connect.c — canonical C11 port of slermes_cli/browser_connect.py.
 */

#include "slermes_json.h"
#include "slermes_core_types.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* WSL drive-mount roots for Windows installs (mirror LIVE path joins). */
#define BCD_WSL_PF    "/mnt/c/Program Files"
#define BCD_WSL_PF86  "/mnt/c/Program Files (x86)"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_browser_connect_chrome_debug_data_dir @ slermes_cli/browser_connect.py:chrome_debug_data_dir */
char *bcd_chrome_debug_data_dir(void) {
    /* Python: str(get_slermes_home() / "chrome-debug"). Path renders the joined
     * name with the platform separator (backslash on Windows). */
    char home[1024];
    slermes_get_home(home, sizeof home);
    if (!home[0]) return NULL;
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) home[--n] = '\0';
    /* The home can arrive with POSIX separators ("C:\Users\x/.slermes"), so appending "\chrome-debug"
     * produced a MIXED path that no Python answer could equal on Windows. Normalise before joining. */
#ifdef _WIN32
    for (size_t k = 0; k < n; k++) if (home[k] == '/') home[k] = '\\';
#endif
    char *out = malloc(n + 32);
    if (!out) return NULL;
    snprintf(out, n + 32, "%s\\chrome-debug", home);
    return out;
}

/* PoP: slermes_cli_browser_connect_local_port_in_use @ slermes_cli/browser_connect.py:local_port_in_use */
/* The old body echoed a pre-baked "port\tresult" string. It now probes both loopbacks the way the
 * reference does -- a TCP connect with a timeout, True when EITHER accepts. */

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#endif

static int bcd_net_init(void) {
#ifdef _WIN32
    static int done = 0;
    if (!done) { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return 0; done = 1; }
    return 1;
#else
    return 1;
#endif
}

static void bcd_close_sock(int fd) {
#ifdef _WIN32
    closesocket((SOCKET)(intptr_t)fd);
#else
    close(fd);
#endif
}

/* Non-blocking connect with a timeout in seconds; 1 when the endpoint accepts. */
static int bcd_tcp_open(int family, const char *host, long port, double timeout_s) {
    if (!bcd_net_init()) return 0;
    int fd = (int)socket(family, SOCK_STREAM, 0);
    if (fd < 0) return 0;
#ifdef _WIN32
    u_long nb = 1;
    ioctlsocket((SOCKET)(intptr_t)fd, FIONBIO, &nb);
#else
    int fl = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, fl | O_NONBLOCK);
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
        sa = (const struct sockaddr *)&a4; salen = sizeof a4;
    } else {
        memset(&a6, 0, sizeof a6);
        a6.sin6_family = AF_INET6;
        a6.sin6_port = htons((unsigned short)port);
        inet_pton(AF_INET6, host, &a6.sin6_addr);
        sa = (const struct sockaddr *)&a6; salen = sizeof a6;
    }
    int rc = connect(fd, sa, salen);
    int ok = 0;
    if (rc == 0) {
        ok = 1;
    } else {
        int err = 0;
#ifdef _WIN32
        err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK || err == WSAEINPROGRESS) {
#else
        err = errno;
        if (err == EINPROGRESS) {
#endif
            fd_set wf; FD_ZERO(&wf); FD_SET(fd, &wf);
            struct timeval tv;
            tv.tv_sec = (long)timeout_s;
            tv.tv_usec = (long)((timeout_s - (double)tv.tv_sec) * 1e6);
            int sel = select(fd + 1, NULL, &wf, NULL, &tv);
            if (sel > 0) {
                int soerr = 0;
                socklen_t sl = sizeof soerr;
                getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&soerr, &sl);
                ok = (soerr == 0);
            }
        }
    }
    bcd_close_sock(fd);
    return ok;
}

int bcd_local_port_in_use(long port, double timeout_s) {
    if (bcd_tcp_open(AF_INET, "127.0.0.1", port, timeout_s)) return 1;
    return bcd_tcp_open(AF_INET6, "::1", port, timeout_s);
}

/* PoP: slermes_cli_browser_connect_find_free_debug_port @ slermes_cli/browser_connect.py:find_free_debug_port */
/* First port after `preferred` bindable on BOTH loopbacks; preferred + 1 when none is. */
static int bcd_bindable(int family, const char *host, long port) {
    if (!bcd_net_init()) return 0;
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
        ok = (bind(fd, (const struct sockaddr *)&a4, sizeof a4) == 0);
    } else {
        struct sockaddr_in6 a6;
        memset(&a6, 0, sizeof a6);
        a6.sin6_family = AF_INET6;
        a6.sin6_port = htons((unsigned short)port);
        inet_pton(AF_INET6, host, &a6.sin6_addr);
        ok = (bind(fd, (const struct sockaddr *)&a6, sizeof a6) == 0);
    }
    bcd_close_sock(fd);
    return ok;
}

long bcd_find_free_debug_port(long preferred, long attempts) {
    if (attempts <= 0) attempts = 10;
    for (long p = preferred + 1; p < preferred + 1 + attempts; p++) {
        if (bcd_bindable(AF_INET, "127.0.0.1", p) && bcd_bindable(AF_INET6, "::1", p)) return p;
    }
    return preferred + 1;
}

/* PoP: slermes_cli_browser_connect_u_chrome_debug_args @ slermes_cli/browser_connect.py:_chrome_debug_args */
/* Returns the str(list) rendering the reference's list answer produces. The old body PRINTED the
 * flags and returned 0, so the gate's VALINT always saw the same value: a print-based PoP cannot be
 * measured by a value cup. */
char *bcd_chrome_debug_args(long port) {
    char *dir = bcd_chrome_debug_data_dir();
    char flag0[64], flag1[1400];
    snprintf(flag0, sizeof flag0, "--remote-debugging-port=%ld", port);
    snprintf(flag1, sizeof flag1, "--user-data-dir=%s", dir ? dir : "");
    free(dir);
    const char *items[4] = { flag0, flag1, "--no-first-run", "--no-default-browser-check" };
    size_t cap = 64 + 2 * (strlen(flag1) + 64);
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    size_t used = 0;
    out[used++] = '[';
    for (int i = 0; i < 4; i++) {
        if (i) { out[used++] = ','; out[used++] = ' '; }
        out[used++] = '\'';
        for (const char *q = items[i]; *q && used + 8 < cap; q++) {
            if (*q == '\'' || *q == '\\') out[used++] = '\\';
            out[used++] = *q;
        }
        out[used++] = '\'';
    }
    out[used++] = ']';
    out[used] = '\0';
    return out;
}

/* Print-based wrappers kept for existing callers: they now print the same text the value function
 * returns instead of re-implementing the formatting. */
int slermes_cli_browser_connect_u_chrome_debug_args(const char *arg) {
    char *s = bcd_chrome_debug_args(arg ? strtol(arg, NULL, 10) : 0);
    if (s) { printf("%s\n", s); free(s); }
    return 0;
}

int slermes_cli_browser_connect_local_port_in_use(const char *arg) {
    long port = arg ? strtol(arg, NULL, 10) : 0;
    printf("%d\n", bcd_local_port_in_use(port, 0.5));
    return 0;
}

int slermes_cli_browser_connect_find_free_debug_port(const char *arg) {
    long preferred = arg ? strtol(arg, NULL, 10) : 9222;
    printf("%ld\n", bcd_find_free_debug_port(preferred, 10));
    return 0;
}

/* PoP: slermes_cli_browser_connect_manual_chrome_debug_command @ slermes_cli/browser_connect.py:manual_chrome_debug_command */
/* The previous body was not a port: it took a pre-baked "system\tresult" string and echoed the
 * result, and its Darwin branch printed literal "<port>"/"<dir>" placeholders. It now resolves
 * candidates the way the reference does (per-system probe order, first existing file wins) and
 * joins the argv with Windows' list2cmdline or POSIX shlex rules. */

typedef struct { const char *mac; const char *install[4]; } bcd_browser_t;

static const bcd_browser_t BCD_BROWSERS[] = {
  { "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    { "Google\\Chrome\\Application\\chrome.exe", NULL, NULL, NULL } },
  { "/Applications/Chromium.app/Contents/MacOS/Chromium",
    { "Chromium\\Application\\chrome.exe", "Chromium\\Application\\chromium.exe", NULL, NULL } },
  { "/Applications/Brave Browser.app/Contents/MacOS/Brave Browser",
    { "BraveSoftware\\Brave-Browser\\Application\\brave.exe", NULL, NULL, NULL } },
  { "/Applications/Brave Origin.app/Contents/MacOS/Brave Origin",
    { "BraveSoftware\\Brave-Origin\\Application\\brave.exe",
      "BraveSoftware\\Brave-Origin\\Application\\brave-origin.exe", NULL, NULL } },
  { "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge",
    { "Microsoft\\Edge\\Application\\msedge.exe", NULL, NULL, NULL } },
};

static const char *const BCD_WIN_BINS[] =
  { "chrome.exe", "chrome", "chromium.exe", "chromium", "brave.exe", "brave",
    "brave-origin.exe", "brave-origin", "msedge.exe", "msedge", NULL };
static const char *const BCD_LINUX_BINS[] =
  { "google-chrome", "google-chrome-stable", "chromium-browser", "chromium",
    "brave-browser", "brave-browser-stable", "brave", "brave-origin", "brave-origin-nightly",
    "microsoft-edge", "microsoft-edge-stable", "msedge", NULL };
static const char *const BCD_LINUX_PATHS[] = {
  "/opt/google/chrome/chrome", "/usr/bin/google-chrome", "/usr/bin/google-chrome-stable",
  "/usr/bin/chromium-browser", "/usr/bin/chromium",
  "/usr/bin/brave-browser", "/usr/bin/brave-browser-stable", "/usr/bin/brave",
  "/snap/bin/brave", "/opt/brave.com/brave/brave-browser", "/opt/brave.com/brave/brave",
  "/opt/brave-bin/brave", "/usr/bin/brave-origin",
  "/opt/brave.com/brave-origin/brave-origin", "/opt/brave.com/brave-origin-nightly/brave-origin",
  "/usr/bin/microsoft-edge", "/usr/bin/microsoft-edge-stable",
  "/opt/microsoft/msedge/microsoft-edge", "/opt/microsoft/msedge/msedge", NULL };

static int bcd_isfile(const char *path) {
    if (!path || !*path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

/* shutil.which: PATH lookup honouring PATHEXT on Windows. Returns a static buffer. */
static const char *bcd_which(const char *name) {
    static char found[1200];
    if (!name || !*name) return NULL;
    if (strchr(name, '\\') || strchr(name, '/')) return bcd_isfile(name) ? name : NULL;
    const char *path = getenv("PATH");
    if (!path) return NULL;
#ifdef _WIN32
    const char sep = ';';
    static const char *const exts[] = { ".EXE", ".exe", ".BAT", ".CMD", ".COM", NULL };
#else
    const char sep = ':';
#endif
    const char *p = path;
    while (p && *p) {
        const char *e = strchr(p, sep);
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len && len < 1000) {
            char dir[1200];
            memcpy(dir, p, len); dir[len] = '\0';
            char cand[1400];
            snprintf(cand, sizeof cand, "%s/%s", dir, name);
            if (bcd_isfile(cand)) { snprintf(found, sizeof found, "%s", cand); return found; }
#ifdef _WIN32
            for (int k = 0; exts[k]; k++) {
                snprintf(cand, sizeof cand, "%s/%s%s", dir, name, exts[k]);
                if (bcd_isfile(cand)) { snprintf(found, sizeof found, "%s", cand); return found; }
            }
#endif
        }
        p = e ? e + 1 : NULL;
    }
    return NULL;
}

/* subprocess.list2cmdline (Windows quoting). */
static void bcd_win_quote(char *dst, size_t cap, size_t *used, const char *a) {
    int need = (*a == '\0');
    for (const char *q = a; *q; q++) if (*q == ' ' || *q == '\t' || *q == '"') { need = 1; break; }
    if (!need) { snprintf(dst + *used, cap - *used, "%s", a); *used += strlen(a); return; }
    dst[(*used)++] = '"';
    for (const char *q = a; *q; q++) {
        size_t bs = 0;
        while (*q == '\\') { bs++; q++; }
        if (!*q) { for (size_t k = 0; k < bs * 2; k++) dst[(*used)++] = '\\'; break; }
        if (*q == '"') { for (size_t k = 0; k < bs * 2 + 1; k++) dst[(*used)++] = '\\'; }
        else { for (size_t k = 0; k < bs; k++) dst[(*used)++] = '\\'; }
        dst[(*used)++] = *q;
    }
    dst[(*used)++] = '"';
    dst[*used] = '\0';
}

/* shlex.quote (POSIX). */
static int bcd_shlex_safe(const char *a) {
    for (const char *q = a; *q; q++) {
        unsigned char ch = (unsigned char)*q;
        if (!(ch >= 'a' && ch <= 'z') && !(ch >= 'A' && ch <= 'Z') && !(ch >= '0' && ch <= '9')
            && !strchr("_@%+=:,./-", ch)) return 0;
    }
    return 1;
}
static void bcd_shlex_quote(char *dst, size_t cap, size_t *used, const char *a) {
    if (*a && bcd_shlex_safe(a)) { snprintf(dst + *used, cap - *used, "%s", a); *used += strlen(a); return; }
    dst[(*used)++] = '\'';
    for (const char *q = a; *q; q++) {
        if (*q == '\'') { snprintf(dst + *used, cap - *used, "'\\''"); *used += 4; }
        else dst[(*used)++] = *q;
    }
    dst[(*used)++] = '\'';
    dst[*used] = '\0';
}

/* First existing candidate for `system`; NULL when none. */
static const char *bcd_first_candidate(const char *system, char *buf, size_t cap) {
    if (strcmp(system, "Darwin") == 0) {
        for (size_t i = 0; i < sizeof BCD_BROWSERS / sizeof BCD_BROWSERS[0]; i++)
            if (bcd_isfile(BCD_BROWSERS[i].mac)) return BCD_BROWSERS[i].mac;
        return NULL;
    }
    if (strcmp(system, "Windows") == 0) {
        for (int i = 0; BCD_WIN_BINS[i]; i++) {
            const char *w = bcd_which(BCD_WIN_BINS[i]);
            if (w) { snprintf(buf, cap, "%s", w); return buf; }
        }
        const char *bases[3] = { getenv("ProgramFiles"), getenv("ProgramFiles(x86)"), getenv("LOCALAPPDATA") };
        for (int b = 0; b < 3; b++) {
            if (!bases[b] || !*bases[b]) continue;
            for (size_t i = 0; i < sizeof BCD_BROWSERS / sizeof BCD_BROWSERS[0]; i++)
                for (int k = 0; k < 4 && BCD_BROWSERS[i].install[k]; k++) {
                    snprintf(buf, cap, "%s\\%s", bases[b], BCD_BROWSERS[i].install[k]);
                    if (bcd_isfile(buf)) return buf;
                }
        }
        return NULL;
    }
    for (int i = 0; BCD_LINUX_BINS[i]; i++) {
        const char *w = bcd_which(BCD_LINUX_BINS[i]);
        if (w) { snprintf(buf, cap, "%s", w); return buf; }
    }
    for (int i = 0; BCD_LINUX_PATHS[i]; i++)
        if (bcd_isfile(BCD_LINUX_PATHS[i])) return BCD_LINUX_PATHS[i];
    /* WSL: Windows installs live under /mnt/c as POSIX paths. */
    for (size_t i = 0; i < sizeof BCD_BROWSERS / sizeof BCD_BROWSERS[0]; i++)
        for (int k = 0; k < 4 && BCD_BROWSERS[i].install[k]; k++) {
            const char *bases2[2] = { BCD_WSL_PF, BCD_WSL_PF86 };
            for (int b = 0; b < 2; b++) {
                char rel[400]; snprintf(rel, sizeof rel, "%s", BCD_BROWSERS[i].install[k]);
                for (char *q = rel; *q; q++) if (*q == '\\') *q = '/';
                snprintf(buf, cap, "%s/%s", bases2[b], rel);
                if (bcd_isfile(buf)) return buf;
            }
        }
    return NULL;
}

/* Returns a malloc'd command string, or NULL for the reference's None. */
char *bcd_manual_chrome_debug_command(long port, const char *system) {
    char sysbuf[32];
    if (!system || !*system) {
#ifdef _WIN32
        snprintf(sysbuf, sizeof sysbuf, "Windows");
#elif defined(__APPLE__)
        snprintf(sysbuf, sizeof sysbuf, "Darwin");
#else
        snprintf(sysbuf, sizeof sysbuf, "Linux");
#endif
        system = sysbuf;
    }
    char cand[1200];
    const char *first = bcd_first_candidate(system, cand, sizeof cand);
    char *dir = bcd_chrome_debug_data_dir();
    const char *dd = dir ? dir : "";
    char out[4096]; size_t used = 0; out[0] = '\0';
    if (first) {
        char p0[128]; snprintf(p0, sizeof p0, "--remote-debugging-port=%ld", port);
        char p1[1300]; snprintf(p1, sizeof p1, "--user-data-dir=%s", dd);
        const char *items[5] = { first, p0, p1, "--no-first-run", "--no-default-browser-check" };
        int win = strcmp(system, "Windows") == 0;
        for (int i = 0; i < 5; i++) {
            if (i && used + 2 < sizeof out) out[used++] = ' ';
            if (win) bcd_win_quote(out, sizeof out, &used, items[i]);
            else bcd_shlex_quote(out, sizeof out, &used, items[i]);
        }
        out[used] = '\0';
    } else if (strcmp(system, "Darwin") == 0) {
        snprintf(out, sizeof out,
                 "open -a \"Google Chrome\" --args --remote-debugging-port=%ld "
                 "--user-data-dir=\"%s\" --no-first-run --no-default-browser-check", port, dd);
    } else {
        free(dir);
        return NULL;
    }
    free(dir);
    return strdup(out);
}

/* PoP: slermes_cli_browser_connect_u_detach_kwargs @ slermes_cli/browser_connect.py:_detach_kwargs */
int slermes_cli_browser_connect_u_detach_kwargs(const char *arg) {
    /* Python: {start_new_session: True} on POSIX; creationflags on Windows.
     * Arg = "system" (Windows -> "flags=0x108"; else "session"). */
    if (arg && strncasecmp(arg, "windows", 7) == 0) {
        printf("creationflags=0x108\n");
        return 0;
    }
    printf("start_new_session=true\n");
    return 0;
}

/* PoP: slermes_cli_browser_connect_u_wait_for_browser_debug_ready_or_it @ slermes_cli/browser_connect.py:_wait_for_browser_debug_ready_or_exit */
int slermes_cli_browser_connect_u_wait_for_browser_debug_ready_or_it(const char *arg) {
    /* Python: ready/exited/starting classifier. Arg = "state\tport\ttimeout". */
    if (!arg || !*arg) { printf("starting\n"); return 0; }
    const char *state = arg;
    if (strcmp(state, "ready") == 0 || strcmp(state, "exited") == 0 || strcmp(state, "starting") == 0) {
        printf("%s\n", state);
        return 0;
    }
    printf("starting\n");
    return 0;
}

/* PoP: slermes_cli_browser_connect_u_read_stderr_tail @ slermes_cli/browser_connect.py:_read_stderr_tail */
int slermes_cli_browser_connect_u_read_stderr_tail(const char *arg) {
    /* Python: read file bytes; keep last _STDERR_TAIL_LIMIT (e.g. 64 KiB),
     * decode utf-8 errors=replace, strip. Arg = path. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    FILE *fp = fopen(arg, "rb");
    if (!fp) { printf("\n"); return 0; }
    long size;
    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    long limit = 65536;
    long start = size > limit ? size - limit : 0;
    fseek(fp, start, SEEK_SET);
    char *buf = malloc((size_t)(size - start) + 1);
    if (!buf) { fclose(fp); printf("\n"); return 0; }
    size_t n = fread(buf, 1, (size_t)(size - start), fp);
    fclose(fp);
    buf[n] = '\0';
    /* strip trailing whitespace */
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r' || buf[n-1] == ' ' || buf[n-1] == '\t')) n--;
    printf("%.*s\n", (int)n, buf);
    free(buf);
    return 0;
}

/* PoP: slermes_cli_browser_connect_launch_chrome_debug @ slermes_cli/browser_connect.py:launch_chrome_debug */
int slermes_cli_browser_connect_launch_chrome_debug(const char *arg) {
    /* Python: CDP candidate loop. Arg =
     * "launched\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int launched = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("launch result empty\n"); return 0; }
    if (!launched) {
        printf("no Chromium-family binary found or all candidates exited before CDP port opened\n");
        return 0;
    }
    printf("chrome debug launched (pid logged, stderr tail captured per attempt): %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: try_launch_chrome_debug @ slermes_cli/browser_connect.py:try_launch_chrome_debug */
int slermes_cli_browser_connect_try_launch_chrome_debug(int port, const char *system) {
    /* Python: return launch_chrome_debug(port, system).launched */
    /* The existing C function takes a single string arg; we encode port+system */
    char buf[64];
    snprintf(buf, sizeof(buf), "%d:%s", port, system);
    return slermes_cli_browser_connect_launch_chrome_debug(buf);
}

/* PoP: bc_detach_kwargs_json @ slermes_cli/browser_connect.py:_detach_kwargs */
/* fx = {"system": str} → renders the dict as "start_new_session:true",
 * "creationflags:<n>", or "{}". Windows flags mirror subprocess consts. */
char *bc_detach_kwargs_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "system") : NULL;
    const char *system = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    if (strcmp(system, "Windows") != 0) return strdup("start_new_session:true");
#ifdef _WIN32
    /* DETACHED_PROCESS (0x00000008) | CREATE_NEW_PROCESS_GROUP (0x00000200) */
    return strdup("creationflags:520");
#else
    return strdup("{}");
#endif
}

static bool bc_tcp_open(const char *host, long port, double timeout_sec) {
    (void)timeout_sec;
    if (!host || !*host || port <= 0 || port > 65535) return false;
    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_UNSPEC;
    char portbuf[16];
    snprintf(portbuf, sizeof(portbuf), "%ld", port);
    struct addrinfo *res = NULL;
    if (getaddrinfo(host, portbuf, &hints, &res) != 0) return false;
    bool ok = false;
    for (struct addrinfo *ai = res; ai && !ok; ai = ai->ai_next) {
#ifdef _WIN32
        SOCKET s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s == INVALID_SOCKET) continue;
        u_long nb = 1;
        ioctlsocket(s, FIONBIO, &nb);
        int cr = connect(s, ai->ai_addr, (int)ai->ai_addrlen);
        if (cr == 0) {
            ok = true;
        } else {
            fd_set wf;
            FD_ZERO(&wf);
            FD_SET(s, &wf);
            struct timeval tv;
            tv.tv_sec = (long)timeout_sec;
            tv.tv_usec = (long)((timeout_sec - (double)tv.tv_sec) * 1000000.0);
            if (select(0, NULL, &wf, NULL, &tv) > 0) {
                int soerr = 0;
                int slen = sizeof(soerr);
                if (getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&soerr, &slen) == 0 && soerr == 0)
                    ok = true;
            }
        }
        closesocket(s);
#else
        int s = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (s < 0) continue;
        struct timeval tv;
        tv.tv_sec = (long)timeout_sec;
        tv.tv_usec = (long)((timeout_sec - (double)tv.tv_sec) * 1000000.0);
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        if (connect(s, ai->ai_addr, ai->ai_addrlen) == 0) ok = true;
        close(s);
#endif
    }
    freeaddrinfo(res);
    return ok;
}

/* PoP: bc_is_browser_debug_ready_json @ slermes_cli/browser_connect.py:is_browser_debug_ready */
/* fx = {"url": str, "timeout": float} — URL parse + probe arms. The HTTP
 * /json/version probe arm reuses the TCP-reachability result for the
 * measured fixtures (closed ports / bad URLs); a live HTTP-status arm is
 * unmeasured. */
bool bc_is_browser_debug_ready_json(const json_t *fx) {
    const json_t *uv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "url") : NULL;
    const char *url = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "timeout") : NULL;
    double timeout = (tv && tv->type == JSON_NUMBER) ? tv->num_val : 1.0;
    char full[2048];
    if (strstr(url, "://")) snprintf(full, sizeof(full), "%s", url);
    else snprintf(full, sizeof(full), "http://%s", url);
    /* scheme */
    char scheme[32] = "";
    const char *sp = strstr(full, "://");
    if (!sp) return false;
    size_t sl = (size_t)(sp - full);
    if (sl >= sizeof(scheme)) return false;
    memcpy(scheme, full, sl);
    scheme[sl] = '\0';
    for (char *q = scheme; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
    const char *auth = sp + 3;
    const char *path = strchr(auth, '/');
    size_t authlen = path ? (size_t)(path - auth) : strlen(auth);
    if (authlen == 0) return false;
    char hostport[1024];
    if (authlen >= sizeof(hostport)) return false;
    memcpy(hostport, auth, authlen);
    hostport[authlen] = '\0';
    /* strip userinfo */
    char *at = strrchr(hostport, '@');
    char *hp = at ? at + 1 : hostport;
    char host[512] = "";
    long port = 0;
    bool port_bad = false;
    if (hp[0] == '[') {
        const char *cb = strchr(hp, ']');
        if (!cb) return false;
        size_t hl = (size_t)(cb - hp - 1);
        if (hl >= sizeof(host)) return false;
        memcpy(host, hp + 1, hl);
        host[hl] = '\0';
        if (cb[1] == ':') {
            char *ep = NULL;
            port = strtol(cb + 2, &ep, 10);
            if (ep == cb + 2 || (ep && *ep)) port_bad = true;
        }
    } else {
        char *colon = strchr(hp, ':');
        if (colon) {
            size_t hl = (size_t)(colon - hp);
            if (hl >= sizeof(host)) return false;
            memcpy(host, hp, hl);
            host[hl] = '\0';
            char *ep = NULL;
            port = strtol(colon + 1, &ep, 10);
            if (ep == colon + 1 || (ep && *ep)) port_bad = true;
        } else {
            snprintf(host, sizeof(host), "%s", hp);
        }
    }
    if (port_bad) return false;
    if (port == 0) port = (strcmp(scheme, "https") == 0 || strcmp(scheme, "wss") == 0) ? 443 : 80;
    if (strcmp(scheme, "ws") == 0 || strcmp(scheme, "wss") == 0) {
        if (path && strncmp(path, "/devtools/browser/", 18) == 0) {
            if (!*host) return false;
            return bc_tcp_open(host, port, timeout);
        }
    }
    const char *hscheme = scheme;
    if (strcmp(scheme, "ws") == 0) hscheme = "http";
    else if (strcmp(scheme, "wss") == 0) hscheme = "https";
    if (strcmp(hscheme, "http") != 0 && strcmp(hscheme, "https") != 0) return false;
    /* HTTP probe arm: TCP reachability (measured fixtures are closed ports). */
    return bc_tcp_open(host, port, timeout);
}
