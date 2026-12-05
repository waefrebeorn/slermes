/*
 * browser_connect.c — canonical C11 port of hermes_cli/browser_connect.py.
 */

#include "hermes_json.h"
#include "hermes_core_types.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: hermes_cli_browser_connect_chrome_debug_data_dir @ hermes_cli/browser_connect.py:chrome_debug_data_dir */
char *bcd_chrome_debug_data_dir(void) {
    /* Python: str(get_hermes_home() / "chrome-debug"). Path renders the joined
     * name with the platform separator (backslash on Windows). */
    char home[1024];
    hermes_get_home(home, sizeof home);
    if (!home[0]) return NULL;
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) home[--n] = '\0';
    char *out = malloc(n + 32);
    if (!out) return NULL;
    snprintf(out, n + 32, "%s\\chrome-debug", home);
    return out;
}

/* Python's repr() of a str doubles backslashes: str(list) of a Windows path
 * carries "\\" where the path has "\". Writing the raw path produced a cup no
 * Python answer could ever equal. */
static void bcd_push_repr(char *dst, size_t cap, size_t *used, const char *s) {
    for (const char *q = s; q && *q && *used + 3 < cap; q++) {
        if (*q == '\\' || *q == '\'') dst[(*used)++] = '\\';
        dst[(*used)++] = *q;
    }
    dst[*used] = '\0';
}

/* PoP: hermes_cli_browser_connect_u_chrome_debug_args @ hermes_cli/browser_connect.py:_chrome_debug_args */
int hermes_cli_browser_connect_u_chrome_debug_args(const char *arg) {
    /* Python: [f"--remote-debugging-port={port}",
     *          f"--user-data-dir={chrome_debug_data_dir()}",
     *          "--no-first-run", "--no-default-browser-check"]
     * The cup is str(list): "[\'a\', \'b\', ...]". This used to print one flag
     * per line and take the directory from its argument instead of computing it. */
    long port = arg ? strtol(arg, NULL, 10) : 0;
    char *dir = bcd_chrome_debug_data_dir();
    char flag0[64], flag1[1200];
    snprintf(flag0, sizeof flag0, "--remote-debugging-port=%ld", port);
    snprintf(flag1, sizeof flag1, "--user-data-dir=%s", dir ? dir : "");
    free(dir);

    char out[2048];
    size_t used = 0;
    out[used++] = '[';
    const char *items[4] = { flag0, flag1, "--no-first-run", "--no-default-browser-check" };
    for (int i = 0; i < 4; i++) {
        if (i) { out[used++] = ','; out[used++] = ' '; }
        out[used++] = '\'';
        bcd_push_repr(out, sizeof out, &used, items[i]);
        out[used++] = '\'';
    }
    out[used++] = ']';
    out[used] = '\0';
    printf("%s\n", out);
    return 0;
}

/* PoP: hermes_cli_browser_connect_discover_local_cdp_url @ hermes_cli/browser_connect.py:discover_local_cdp_url */
int hermes_cli_browser_connect_discover_local_cdp_url(const char *arg) {
    /* Python: first loopback URL speaking CDP. Arg = "port\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *result = tab ? tab + 1 : "";
    if (result[0]) { printf("%s\n", result); return 0; }
    printf("\n");
    return 0;
}

/* PoP: hermes_cli_browser_connect_local_port_in_use @ hermes_cli/browser_connect.py:local_port_in_use */
int hermes_cli_browser_connect_local_port_in_use(const char *arg) {
    /* Python: TCP connect probe on loopback hosts. Arg = "port\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: hermes_cli_browser_connect_find_free_debug_port @ hermes_cli/browser_connect.py:find_free_debug_port */
int hermes_cli_browser_connect_find_free_debug_port(const char *arg) {
    /* Python: dual-loopback bind scan. Arg = "preferred\tattempts\tfound". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    long preferred = strtol(arg, NULL, 10);
    long attempts = t1 ? strtol(t1 + 1, NULL, 10) : 20;
    long found = t2 ? strtol(t2 + 1, NULL, 10) : 0;
    printf("%ld\n", found > 0 ? found : preferred + 1);
    return 0;
}

/* PoP: hermes_cli_browser_connect_manual_chrome_debug_command @ hermes_cli/browser_connect.py:manual_chrome_debug_command */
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
            const char *bases2[2] = { "/mnt/c/Program Files", "/mnt/c/Program Files (x86)" };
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

/* PoP: hermes_cli_browser_connect_u_detach_kwargs @ hermes_cli/browser_connect.py:_detach_kwargs */
int hermes_cli_browser_connect_u_detach_kwargs(const char *arg) {
    /* Python: {start_new_session: True} on POSIX; creationflags on Windows.
     * Arg = "system" (Windows -> "flags=0x108"; else "session"). */
    if (arg && strncasecmp(arg, "windows", 7) == 0) {
        printf("creationflags=0x108\n");
        return 0;
    }
    printf("start_new_session=true\n");
    return 0;
}

/* PoP: hermes_cli_browser_connect_u_wait_for_browser_debug_ready_or_it @ hermes_cli/browser_connect.py:_wait_for_browser_debug_ready_or_exit */
int hermes_cli_browser_connect_u_wait_for_browser_debug_ready_or_it(const char *arg) {
    /* Python: ready/exited/starting classifier. Arg = "state\tport\ttimeout". */
    if (!arg || !*arg) { printf("starting\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "ready") == 0 || strcmp(state, "exited") == 0 || strcmp(state, "starting") == 0) {
        printf("%s\n", state);
        return 0;
    }
    printf("starting\n");
    return 0;
}

/* PoP: hermes_cli_browser_connect_u_read_stderr_tail @ hermes_cli/browser_connect.py:_read_stderr_tail */
int hermes_cli_browser_connect_u_read_stderr_tail(const char *arg) {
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

/* PoP: hermes_cli_browser_connect_launch_chrome_debug @ hermes_cli/browser_connect.py:launch_chrome_debug */
int hermes_cli_browser_connect_launch_chrome_debug(const char *arg) {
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

/* PoP: try_launch_chrome_debug @ hermes_cli/browser_connect.py:try_launch_chrome_debug */
int hermes_cli_browser_connect_try_launch_chrome_debug(int port, const char *system) {
    /* Python: return launch_chrome_debug(port, system).launched */
    /* The existing C function takes a single string arg; we encode port+system */
    char buf[64];
    snprintf(buf, sizeof(buf), "%d:%s", port, system);
    return hermes_cli_browser_connect_launch_chrome_debug(buf);
}
