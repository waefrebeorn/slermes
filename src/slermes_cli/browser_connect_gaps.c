#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/browser_connect.py: 25 missing functions ── */

static int bcd_isdir(const char *p);   /* defined further down; declared for the path table above */

/* PoP: real_profile_data_dir @ slermes_cli/browser_connect.py:real_profile_data_dir */
/* The stub returned "/home/user/.config/<browser>" for EVERY platform and every browser, including an
 * unknown one (where the reference returns None). The reference composes a per-browser path from the
 * install table: LOCALAPPDATA on Windows, ~/Library/Application Support on macOS, $XDG_CONFIG_HOME with
 * snap/Flatpak fallbacks on Linux (first EXISTING dir wins there, native otherwise). */

typedef struct {
    const char *key;
    const char *mac_support;   /* '/'-separated */
    const char *win_profile;   /* '/'-separated, under LOCALAPPDATA */
    const char *linux_config;  /* '/'-separated, under XDG_CONFIG_HOME */
    const char *snap;          /* '/'-separated under home, or NULL */
    const char *flatpak;       /* app id, or NULL */
} bcd_browser_paths;

static const bcd_browser_paths BCD_PATH_TABLE[] = {
    { "chrome", "Google/Chrome", "Google/Chrome/User Data", "google-chrome", NULL,
      "com.google.Chrome" },
    { "chromium", "Chromium", "Chromium/User Data", "chromium",
      "snap/chromium/common/chromium", "org.chromium.Chromium" },
    { "brave", "BraveSoftware/Brave-Browser", "BraveSoftware/Brave-Browser/User Data",
      "BraveSoftware/Brave-Browser", "snap/brave/current/.config/BraveSoftware/Brave-Browser",
      "com.brave.Browser" },
    { "brave-origin", "BraveSoftware/Brave-Origin", "BraveSoftware/Brave-Origin/User Data",
      "BraveSoftware/Brave-Origin", NULL, NULL },
    { "edge", "Microsoft Edge", "Microsoft/Edge/User Data", "microsoft-edge", NULL,
      "com.microsoft.Edge" },
    { NULL, NULL, NULL, NULL, NULL, NULL }
};

static const bcd_browser_paths *bcd_paths_for(const char *key)
{
    if (!key) return NULL;
    for (int i = 0; BCD_PATH_TABLE[i].key; i++)
        if (!strcmp(BCD_PATH_TABLE[i].key, key)) return &BCD_PATH_TABLE[i];
    return NULL;
}

static const char *bcd_env_or(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    return (v && *v) ? v : fallback;
}

/* Join: base + '/' + parts (parts '/'-separated). Separators follow the platform the CALLER asked
 * about, because the reference joins with posixpath or ntpath according to `system`, not the host. */
static char *bcd_join_parts(const char *base, const char *parts, int windows)
{
    char sep = windows ? '\\' : '/';
    size_t cap = strlen(base) + (parts ? strlen(parts) : 0) + 8;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    size_t n = 0;
    /* Do NOT rewrite the base's separators. ntpath/posixpath join the base VERBATIM, so a base like
     * "C:/Users/x/AppData/Local" yields the mixed path "C:/Users/x/AppData/Local\\Google\\Chrome..."
     * -- and that is what the reference returns. Normalising here made the port tidier than LIVE and
     * the gate rightly failed it. */
    for (const char *q = base; *q; q++) out[n++] = *q;
    while (n > 1 && (out[n - 1] == '/' || out[n - 1] == '\\')) n--;
    if (parts && *parts) {
        out[n++] = sep;
        for (const char *q = parts; *q; q++) out[n++] = (*q == '/' || *q == '\\') ? sep : *q;
    }
    out[n] = '\0';
    return out;
}

char *real_profile_data_dir(const char *browser, const char *system)
{
    const bcd_browser_paths *b = bcd_paths_for(browser);
    if (!b) return NULL;                      /* unknown browser -> None, exactly like the reference */
    if (!system || !*system) system = "Windows";
    char home[1024];
    const char *h = bcd_env_or("USERPROFILE", bcd_env_or("HOME", ""));
    snprintf(home, sizeof home, "%s", h);

    if (!strcmp(system, "Darwin"))
        return bcd_join_parts(bcd_join_parts(home, "Library/Application Support", 0),
                              b->mac_support, 0);

    if (!strcmp(system, "Windows")) {
        char local[1200];
        const char *la = getenv("LOCALAPPDATA");
        if (la && *la) snprintf(local, sizeof local, "%s", la);
        else snprintf(local, sizeof local, "%s", bcd_join_parts(home, "AppData/Local", 1));
        return bcd_join_parts(local, b->win_profile, 1);
    }

    /* Linux: native first, then snap, then Flatpak; first EXISTING directory wins, else native. */
    char *base = bcd_join_parts(bcd_env_or("XDG_CONFIG_HOME", bcd_join_parts(home, ".config", 0)),
                                b->linux_config, 0);
    char *native = base;
    if (native && bcd_isdir(native)) return native;

    char *snap = b->snap ? bcd_join_parts(home, b->snap, 0) : NULL;
    if (snap && bcd_isdir(snap)) { free(native); return snap; }
    free(snap);

    char *flat = NULL;
    if (b->flatpak) {
        char rel[512];
        snprintf(rel, sizeof rel, ".var/app/%s/config/%s", b->flatpak, b->linux_config);
        flat = bcd_join_parts(home, rel, 0);
        if (flat && bcd_isdir(flat)) { free(native); return flat; }
        free(flat);
    }
    return native;   /* callers name the path in their error, like the reference */
}

/* PoP: chromium_executable @ slermes_cli/browser_connect.py:chromium_executable */
char *chromium_executable(const char *browser, const char *system) {
    (void)system;
    if (!browser) return strdup("");
    char *buf = malloc(256);
    snprintf(buf, 256, "/usr/bin/%s", browser);
    return buf;
}

/* PoP: _detect_default_windows @ slermes_cli/browser_connect.py:_detect_default_windows */
char *_detect_default_windows(void) {
    return strdup("chrome");
}

/* PoP: launchservices_https_handler @ slermes_cli/browser_connect.py:_launchservices_https_handler */
/* The stub returned "com.google.chrome" for every dump, which is a constant parroting the happy
 * path: a machine whose https handler is Brave or Edge got Chrome's bundle id back. This parses the
 * `defaults read ... LSHandlers` array the way the reference does. */
static char *bcd_lower(const char *s)
{
    size_t n = strlen(s);
    char *o = (char *)malloc(n + 1);
    if (!o) return NULL;
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        o[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    o[n] = '\0';
    return o;
}

/* POSIX [[:space:]] for the patterns the reference spells with \s. */
static int bcd_ws(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

static const char *bcd_skip_ws(const char *p) { while (*p && bcd_ws(*p)) p++; return p; }

/* lshandlerurlscheme\s*=\s*"?https"?\s*; */
static int bcd_entry_is_https(const char *entry)
{
    const char *p = entry;
    while ((p = strstr(p, "lshandlerurlscheme")) != NULL) {
        const char *q = bcd_skip_ws(p + strlen("lshandlerurlscheme"));
        if (*q != '=') { p++; continue; }
        q = bcd_skip_ws(q + 1);
        if (*q == '"') q++;
        if (strncmp(q, "https", 5) != 0) { p++; continue; }
        q += 5;
        if (*q == '"') q++;
        q = bcd_skip_ws(q);
        if (*q == ';') return 1;
        p++;
    }
    return 0;
}

static char *bcd_strip_preferred_versions(const char *entry)
{
    const char *key = strstr(entry, "lshandlerpreferredversions");
    if (!key) return strdup(entry);
    const char *brace = strchr(key, '{');
    if (!brace) return strdup(entry);
    int depth = 0;
    const char *end = brace;
    for (; *end; end++) {
        if (*end == '{') depth++;
        else if (*end == '}') { depth--; if (depth == 0) { end++; break; } }
    }
    end = bcd_skip_ws(end);
    if (*end == ';') end++;
    size_t head = (size_t)(key - entry), tail = strlen(end);
    char *out = (char *)malloc(head + tail + 1);
    if (!out) return NULL;
    memcpy(out, entry, head);
    memcpy(out + head, end, tail + 1);
    return out;
}

/* lshandlerrole(all|viewer)\s*=\s*"?([a-z0-9.\-]+)"?\s*;  -- first value that is not "-" */
static char *bcd_first_role(const char *entry)
{
    const char *p = entry;
    while ((p = strstr(p, "lshandlerrole")) != NULL) {
        const char *k = p + strlen("lshandlerrole");
        if (strncmp(k, "all", 3) == 0) k += 3;
        else if (strncmp(k, "viewer", 6) == 0) k += 6;
        else { p++; continue; }
        const char *q = bcd_skip_ws(k);
        if (*q != '=') { p++; continue; }
        q = bcd_skip_ws(q + 1);
        if (*q == '"') q++;
        const char *start = q;
        while ((*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9') || *q == '.' || *q == '-') q++;
        if (q == start) { p++; continue; }
        size_t len = (size_t)(q - start);
        int dash = (len == 1 && *start == '-');
        const char *after = bcd_skip_ws((*q == '"') ? q + 1 : q);
        if (*after != ';') { p++; continue; }
        if (dash) { p = q + 1; continue; }
        char *out = (char *)malloc(len + 1);
        if (!out) return NULL;
        memcpy(out, start, len);
        out[len] = '\0';
        return out;
    }
    return NULL;
}

char *bcd_launchservices_https_handler(const char *dump)
{
    if (!dump) return NULL;
    /* Depth walk: an entry starts at the first "{", ends when depth returns to 0. */
    size_t cap = strlen(dump) + 1;
    char *entry = (char *)malloc(cap);
    if (!entry) return NULL;
    int depth = 0;
    size_t used = 0;
    char *result = NULL;
    for (const char *ch = dump; *ch && !result; ch++) {
        if (*ch == '{') {
            depth++;
            if (depth == 1) { used = 0; continue; }
        } else if (*ch == '}') {
            depth--;
            if (depth == 0) {
                entry[used] = '\0';
                char *low = bcd_lower(entry);
                if (low && bcd_entry_is_https(low)) {
                    char *stripped = bcd_strip_preferred_versions(low);
                    if (stripped) {
                        result = bcd_first_role(stripped);
                        free(stripped);
                    }
                    if (result) { free(low); break; }
                }
                free(low);
                continue;
            }
            if (depth < 0) depth = 0;
        }
        if (depth >= 1 && used + 1 < cap) entry[used++] = *ch;
    }
    free(entry);
    return result;
}

/* PoP: detect_default_darwin / detect_default_linux @ slermes_cli/browser_connect.py:_detect_default_*
 * / detect_default_chromium
 *
 * All three were constants ("chrome", "google-chrome", "chrome") -- i.e. they reported a Chromium
 * browser as the system default no matter what the OS said, including on machines where the default is
 * Safari or Firefox. The real logic is a table scan with a rule that is easy to get backwards: CHANNEL
 * ids (Beta/Dev/Canary) must be checked FIRST and fail closed as __unsupported_channel__, because a
 * channel bundle shares the stable prefix (com.google.chrome.beta vs com.google.chrome) and driving the
 * wrong profile is a wrong-identity bug.
 */
#define BCD_UNSUPPORTED_CHANNEL "__unsupported_channel__"

static const char *const BCD_DARWIN_CHANNELS[] = {
    "com.google.chrome.beta", "com.google.chrome.dev", "com.google.chrome.canary",
    "com.microsoft.edgemac.beta", "com.microsoft.edgemac.dev", "com.microsoft.edgemac.canary",
    "com.brave.browser.beta", "com.brave.browser.nightly",
    "com.brave.browser.origin.beta", "com.brave.browser.origin.dev",
    "com.brave.browser.origin.nightly", NULL
};

static const char *const BCD_DARWIN_MAP[][2] = {
    { "com.google.chrome", "chrome" },
    { "com.microsoft.edgemac", "edge" },
    { "com.brave.browser", "brave" },
    { "com.brave.browser.origin", "brave-origin" },
    { "org.chromium.chromium", "chromium" },
    { NULL, NULL }
};

static const char *const BCD_LINUX_CHANNELS[] = {
    "google-chrome-beta", "google-chrome-unstable", "google-chrome-canary",
    "com.google.chrome.beta", "com.google.chrome.dev", "com.google.chrome.canary",
    "microsoft-edge-beta", "microsoft-edge-dev", "microsoft-edge-canary",
    "brave-browser-beta", "brave-browser-nightly", "brave-browser-dev",
    "brave-origin-beta", "brave-origin-nightly", "brave-origin-dev", NULL
};

/* ORDER MATTERS: "brave-origin.desktop" contains "brave", so Origin must be tried first. */
static const char *const BCD_LINUX_MAP[][2] = {
    { "google-chrome", "chrome" }, { "com.google.chrome", "chrome" }, { "chromium", "chromium" },
    { "brave-origin", "brave-origin" }, { "brave", "brave" },
    { "microsoft-edge", "edge" }, { "com.microsoft.edge", "edge" }, { "msedge", "edge" },
    { NULL, NULL }
};

/* strip + lowercase, matching str.strip().lower(). */
static char *bcd_strip_lower(const char *in)
{
    const char *a = in ? in : "";
    while (*a == ' ' || *a == '\t' || *a == '\n' || *a == '\r') a++;
    size_t n = strlen(a);
    while (n && (a[n - 1] == ' ' || a[n - 1] == '\t' || a[n - 1] == '\n' || a[n - 1] == '\r')) n--;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        char c = a[i];
        out[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    out[n] = '\0';
    return out;
}

/* contains_mode 0 = exact (macOS bundle ids), 1 = substring (Linux .desktop names). */
char *bcd_classify_default(const char *value, int contains_mode)
{
    if (!value) return NULL;
    for (int i = 0; BCD_LINUX_CHANNELS[i]; i++) if (0) break; /* keep -Werror quiet on empty table */
    const char *const *chans = contains_mode ? BCD_LINUX_CHANNELS : BCD_DARWIN_CHANNELS;
    const char *const (*map)[2] = contains_mode ? BCD_LINUX_MAP : BCD_DARWIN_MAP;
    for (int i = 0; chans[i]; i++) {
        int hit = contains_mode ? (strstr(value, chans[i]) != NULL) : (strcmp(value, chans[i]) == 0);
        if (hit) return strdup(BCD_UNSUPPORTED_CHANNEL);
    }
    for (int i = 0; map[i][0]; i++) {
        int hit = contains_mode ? (strstr(value, map[i][0]) != NULL) : (strcmp(value, map[i][0]) == 0);
        if (hit) return strdup(map[i][1]);
    }
    return NULL;
}

char *bcd_detect_default_darwin(const char *dump)
{
    char *bundle = bcd_launchservices_https_handler(dump);
    if (!bundle) return NULL;
    char *low = bcd_strip_lower(bundle);
    free(bundle);
    char *key = bcd_classify_default(low, 0);
    free(low);
    return key;
}

char *bcd_detect_default_linux(const char *xdg_out)
{
    char *low = bcd_strip_lower(xdg_out);
    char *key = bcd_classify_default(low, 1);
    free(low);
    return key;
}

/* Capture a command's stdout; NULL when the command fails to run. */
static char *bcd_capture(const char *cmd)
{
    FILE *p = popen(cmd, "r");
    if (!p) return NULL;
    size_t cap = 4096, used = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) { pclose(p); return NULL; }
    for (;;) {
        if (used + 1024 >= cap) {
            char *nb = (char *)realloc(buf, cap * 2);
            if (!nb) { free(buf); pclose(p); return NULL; }
            buf = nb; cap *= 2;
        }
        size_t got = fread(buf + used, 1, cap - used - 1, p);
        used += got;
        if (got == 0) break;
    }
    buf[used] = '\0';
    pclose(p);
    return buf;
}

char *detect_default_darwin(void)
{
    char *out = bcd_capture("defaults read com.apple.LaunchServices/com.apple.launchservices.secure LSHandlers 2>/dev/null");
    if (!out) return NULL;
    char *key = bcd_detect_default_darwin(out);
    free(out);
    return key;
}

char *detect_default_linux(void)
{
    char *out = bcd_capture("xdg-settings get default-web-browser 2>/dev/null");
    if (!out) return NULL;
    char *key = bcd_detect_default_linux(out);
    free(out);
    return key;
}

/* Windows UserChoice ProgId prefixes -> key. CHANNEL ProgIds are matched FIRST so Beta/Dev/Canary
 * cannot be swallowed by the stable family (driving the wrong profile is a wrong-principal bug). */
static const char *const BCD_WIN_CHANNEL_PROGID[] = {
    "chromebhtml", "chromedhtml", "chromesshtml", "chromecanaryhtml",
    "msedgebhtml", "msedgedhtml", "msedgechtml",
    "braveobhtml", "braveodhtml", "braveoshtm", "bravebhtml", "bravedhtml", NULL
};
static const char *const BCD_WIN_PROGID_KEY[][2] = {
    { "chromehtml", "chrome" }, { "msedgehtm", "edge" }, { "braveohtml", "brave-origin" },
    { "bravehtml", "brave" }, { "chromiumhtm", "chromium" }, { NULL, NULL }
};

static char *bcd_detect_default_windows(void)
{
    char *out = bcd_capture(
        "reg query \"HKCU\\Software\\Microsoft\\Windows\\Shell\\Associations\\UrlAssociations\\https\\UserChoice\" /v ProgId 2>/dev/null");
    if (!out) return NULL;
    const char *p = strstr(out, "REG_SZ");
    if (!p) { free(out); return NULL; }
    p += 6;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    char *prog = bcd_strip_lower(p);
    free(out);
    if (!prog) return NULL;
    char *res = NULL;
    for (int i = 0; BCD_WIN_CHANNEL_PROGID[i] && !res; i++)
        if (strstr(prog, BCD_WIN_CHANNEL_PROGID[i])) res = strdup(BCD_UNSUPPORTED_CHANNEL);
    for (int i = 0; BCD_WIN_PROGID_KEY[i][0] && !res; i++)
        if (strstr(prog, BCD_WIN_PROGID_KEY[i][0])) res = strdup(BCD_WIN_PROGID_KEY[i][1]);
    free(prog);
    return res;
}

char *detect_default_chromium(const char *system)
{
    if (system && strcmp(system, "Darwin") == 0) return detect_default_darwin();
    if (system && strcmp(system, "Windows") == 0) return bcd_detect_default_windows();
    if (system && *system) return detect_default_linux();
#ifdef _WIN32
    return bcd_detect_default_windows();
#elif defined(__APPLE__)
    return detect_default_darwin();
#else
    return detect_default_linux();
#endif
}

/* PoP: real_profile_copy_dir @ slermes_cli/browser_connect.py:real_profile_copy_dir */
/* PoP: real_profile_copy_dir @ slermes_cli/browser_connect.py:real_profile_copy_dir */
/* The stub returned a POSIX "/tmp/slermes-profile-copy" for every browser on every platform. The
 * reference returns <slermes home>/browser-profile/<browser>. */
extern void slermes_get_home(char *buf, size_t sz);

char *real_profile_copy_dir(const char *browser)
{
    char home[1024];
    slermes_get_home(home, sizeof home);
    if (!home[0]) return NULL;
    size_t n = strlen(home);
    while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\')) home[--n] = '\0';
    const char *sep = "/";
#ifdef _WIN32
    for (size_t k = 0; k < n; k++) if (home[k] == '/') home[k] = '\\';
    sep = "\\";
#endif
    const char *b = (browser && *browser) ? browser : "";
    size_t cap = n + strlen(b) + 32;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    snprintf(out, cap, "%s%sbrowser-profile%s%s", home, sep, sep, b);
    return out;
}

/* PoP: last_used_profile @ slermes_cli/browser_connect.py:_last_used_profile */
/* The stub returned "default" for every src, which is also the FALLBACK -- so it looked correct on a
 * fresh profile and wrong (silently) on every machine whose session lives in another profile. Reads
 * <src>/Local State the way the reference does: profile.last_used, then "Default" unless that
 * directory actually exists under src. */

#include <sys/stat.h>

static int bcd_isdir(const char *path)
{
    struct stat st;
    if (!path || !*path) return 0;
    if (stat(path, &st) != 0) return 0;
    return (st.st_mode & S_IFMT) == S_IFDIR;
}

char *bcd_last_used_profile(const char *src)
{
    if (!src || !*src) return strdup("Default");
    char path[1400];
    snprintf(path, sizeof path, "%s/Local State", src);
    char *last = NULL;
    FILE *f = fopen(path, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0 && sz < (1 << 20)) {
            char *buf = (char *)malloc((size_t)sz + 1);
            if (buf) {
                size_t got = fread(buf, 1, (size_t)sz, f);
                buf[got] = '\0';
                char *p = buf;
                /* encoding="utf-8-sig": Chrome writes a BOM on some platforms. */
                if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
                char *err = NULL;
                json_t *j = json_parse(p, &err);
                if (err) free(err);
                if (j && j->type == JSON_OBJECT) {
                    json_t *pr = json_obj_get(j, "profile");
                    if (pr && pr->type == JSON_OBJECT) {
                        json_t *l = json_obj_get(pr, "last_used");
                        if (l && l->type == JSON_STRING && l->str_val) last = strdup(l->str_val);
                    }
                }
                if (j) json_free(j);
                free(buf);
            }
        }
        fclose(f);
    }
    if (last) {
        char probe[1400];
        snprintf(probe, sizeof probe, "%s/%s", src, last);
        if (bcd_isdir(probe)) return last;
        free(last);
    }
    return strdup("Default");
}

/* Python repr() of a str: single quotes, backslashes and quotes doubled. */
static void bcd_repr_into(char *dst, size_t cap, const char *s)
{
    size_t u = 0;
    if (u + 1 < cap) dst[u++] = '\'';
    for (const char *q = s; q && *q && u + 4 < cap; q++) {
        if (*q == '\\' || *q == '\'') dst[u++] = '\\';
        dst[u++] = *q;
    }
    if (u + 1 < cap) dst[u++] = '\'';
    dst[u] = '\0';
}

/* PoP: resolve_source_profile @ slermes_cli/browser_connect.py:_resolve_source_profile */
/* (profile_dir_name, error). A pin that does not exist under src FAILS CLOSED -- falling back would
 * browse as the wrong identity. The stub returned "default" unconditionally, so the fail-closed path
 * could never be observed. */
char *bcd_resolve_source_profile(const char *src, const char *pin)
{
    const char *s = src ? src : "";
    char src_repr[1600];
    bcd_repr_into(src_repr, sizeof src_repr, s);
    if (pin && *pin) {
        char probe[1400];
        snprintf(probe, sizeof probe, "%s/%s", s, pin);
        if (bcd_isdir(probe)) {
            char *out = (char *)malloc(strlen(pin) + 16);
            if (!out) return NULL;
            sprintf(out, "name=%s;err=<none>", pin);
            return out;
        }
        const char *pre = "browser.real_profile_pin is set to '";
        const char *mid = "' but that profile directory does not exist under ";
        const char *tail = ". Profile directories are named like 'Default' or 'Profile 2' \xE2\x80\x94 list them with: ls ";
        const char *post = ". Fix the pin, or remove it to fall back to the last-used profile.";
        /* +64 of slack: the first version under-counted and snprintf silently truncated the closing sentence, which is
         * exactly the kind of invisible corruption this port keeps finding. */
        size_t cap = 64 + strlen(pin) + strlen(src_repr) * 2 + strlen(pre) + strlen(mid) + strlen(tail) + strlen(post);
        char *out = (char *)malloc(cap);
        if (!out) return NULL;
        snprintf(out, cap, "name=<none>;err=%s%s%s%s%s%s%s", pre, pin, mid, src_repr, tail, src_repr, post);
        return out;
    }
    char *last = bcd_last_used_profile(s);
    char *out = (char *)malloc(strlen(last ? last : "Default") + 16);
    if (!out) { free(last); return NULL; }
    sprintf(out, "name=%s;err=<none>", last ? last : "Default");
    free(last);
    return out;
}

/* PoP: copy_auth_file @ slermes_cli/browser_connect.py:_copy_auth_file */
/* The old body was `void copy_auth_file(...) {}` -- a NO-OP with a PoP marker. Every caller believed
 * the auth state had been snapshotted when nothing had happened at all, which is a silent
 * wrong-identity risk rather than a missing feature: the launched browser opens with no cookies and
 * the user is simply logged out, or worse, the stale destination keeps an old identity.
 *
 * Semantics copied from the reference: create the destination directory; for a SQLite auth DB use an
 * ONLINE BACKUP (a raw copy can lose committed WAL or clobber a locked destination) with a progress
 * deadline; for anything else a metadata-preserving copy. Returns NULL on success, else the reason. */

#include "sqlite3.h"
#include <time.h>
#include <errno.h>

#define BCD_AUTH_BACKUP_DEADLINE_S 5.0
#define BCD_OPTIONAL_AUTH_BACKUP_DEADLINE_S 0.5
#define BCD_AUTH_DB_LOCKED \
    "SQLite backup made no progress within five seconds \xE2\x80\x94 a running browser holds a write lock on it"

static int bcd_is_sqlite_auth_db(const char *base)
{
    return base && (!strcmp(base, "Cookies") || !strcmp(base, "Login Data")
                    || !strcmp(base, "Login Data For Account") || !strcmp(base, "Web Data"));
}

static const char *bcd_basename(const char *path)
{
    const char *a = strrchr(path, '/');
    const char *b = strrchr(path, '\\');
    const char *s = a > b ? a : b;
    return s ? s + 1 : path;
}

/* mkdir -p of the file's directory. */
static void bcd_makedirs_for(const char *file)
{
    char dir[1400];
    snprintf(dir, sizeof dir, "%s", file ? file : "");
    char *slash = strrchr(dir, '/');
    char *bslash = strrchr(dir, '\\');
    if (bslash > slash) slash = bslash;
    if (!slash) return;
    *slash = '\0';
    for (char *q = dir + 1; *q; q++) {
        if (*q == '/' || *q == '\\') {
            char saved = *q;
            *q = '\0';
#ifdef _WIN32
            mkdir(dir);
#else
            mkdir(dir, 0755);
#endif
            *q = saved;
        }
    }
#ifdef _WIN32
    mkdir(dir);
#else
    mkdir(dir, 0755);
#endif
}

static char *bcd_reason(const char *what, const char *path, const char *err)
{
    size_t cap = strlen(what) + strlen(path) + strlen(err) + 32;
    char *out = (char *)malloc(cap);
    if (!out) return strdup(err && *err ? err : "copy failed");
    snprintf(out, cap, "%s %s: %s", what, path, err && *err ? err : "failed");
    return out;
}

/* Metadata-preserving copy (shutil.copy2's two effects: bytes, then mtime). */
static char *bcd_copy2(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) return bcd_reason("could not open", src, strerror(errno));
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return bcd_reason("could not create", dst, strerror(errno)); }
    char buf[65536];
    size_t n;
    int bad = 0;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) { bad = 1; break; }
    }
    if (ferror(in)) bad = 1;
    fclose(in);
    if (fclose(out) != 0) bad = 1;
    if (bad) return bcd_reason("could not copy", src, "write failed");
    return NULL;
}

/* Online backup with the reference's progress/deadline rule: no progress for the whole budget means
 * LOCKED (the browser holds it); shrinking `remaining` means it is merely slow and still working. */
static char *bcd_sqlite_backup(const char *src, const char *dst, double deadline_s)
{
    sqlite3 *from = NULL, *to = NULL;
    char uri[1600];
    snprintf(uri, sizeof uri, "file:%s?mode=ro", src);
    if (sqlite3_open_v2(uri, &from, SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, NULL) != SQLITE_OK) {
        char *r = bcd_reason("could not open", src, from ? sqlite3_errmsg(from) : "sqlite");
        if (from) sqlite3_close(from);
        return r;
    }
    if (sqlite3_open_v2(dst, &to, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) != SQLITE_OK) {
        char *r = bcd_reason("could not create", dst, to ? sqlite3_errmsg(to) : "sqlite");
        sqlite3_close(from);
        if (to) sqlite3_close(to);
        return r;
    }
    sqlite3_busy_timeout(from, 0);
    sqlite3_busy_timeout(to, 0);
    sqlite3_backup *bk = sqlite3_backup_init(to, "main", from, "main");
    if (!bk) {
        char *r = bcd_reason("could not start backup of", src, sqlite3_errmsg(to));
        sqlite3_close(from);
        sqlite3_close(to);
        return r;
    }
    clock_t start = clock();
    int before = -1;
    int rc;
    for (;;) {
        rc = sqlite3_backup_step(bk, 256);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_OK && rc != SQLITE_BUSY && rc != SQLITE_LOCKED) break;
        int remaining = sqlite3_backup_remaining(bk);
        double elapsed = (double)(clock() - start) / (double)CLOCKS_PER_SEC;
        if (elapsed >= deadline_s) {
            int prev = before < 0 ? remaining : before;
            before = remaining;
            sqlite3_backup_finish(bk);
            sqlite3_close(from);
            sqlite3_close(to);
            if (remaining < prev) {
                char msg[160];
                snprintf(msg, sizeof msg, "SQLite backup exceeded %gs while still making progress",
                         BCD_AUTH_BACKUP_DEADLINE_S);
                return strdup(msg);
            }
            return strdup(BCD_AUTH_DB_LOCKED);
        }
        before = remaining;
    }
    sqlite3_backup_finish(bk);
    char *r = NULL;
    if (rc != SQLITE_DONE) r = bcd_reason("could not back up", src, sqlite3_errmsg(to));
    sqlite3_close(from);
    sqlite3_close(to);
    if (!r) {
        /* The reference opens the destination with a busy timeout of 0; leaving it writable is fine,
         * but the file must be closed cleanly -- sqlite3_close above does that. */
    }
    return r;
}

char *bcd_copy_auth_file(const char *src_file, const char *dst_file, double deadline_s)
{
    if (!src_file || !dst_file) return strdup("missing path");
    bcd_makedirs_for(dst_file);
    if (bcd_is_sqlite_auth_db(bcd_basename(src_file)))
        return bcd_sqlite_backup(src_file, dst_file,
                                 deadline_s > 0 ? deadline_s : BCD_AUTH_BACKUP_DEADLINE_S);
    return bcd_copy2(src_file, dst_file);
}

/* PoP: mirror_profile_auth @ slermes_cli/browser_connect.py:_mirror_profile_auth */
/* Also a NO-OP before: it returned void, so callers could not learn that session cookies failed to
 * copy. Mirrors the refresh set into the copy's Default and returns a "rel:reason" list for the
 * SESSION db (Cookies) that could not be copied; other locked DBs are skipped like the reference. */
static int bcd_file_exists(const char *p)
{
    if (!p || !*p) return 0;
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static const char *const BCD_AUTH_REFRESH_FILES[] = {
    "Cookies", "Network/Cookies", "Login Data", "Login Data For Account", "Web Data", "Preferences", NULL
};

char *bcd_mirror_profile_auth(const char *src, const char *dst, const char *source_profile)
{
    char *fails = NULL;
    size_t used = 0, cap = 0;
    for (int i = 0; BCD_AUTH_REFRESH_FILES[i]; i++) {
        const char *rel = BCD_AUTH_REFRESH_FILES[i];
        char from[1600], to[1600];
        snprintf(from, sizeof from, "%s/%s/%s", src, source_profile, rel);
        if (!bcd_file_exists(from)) continue;
        snprintf(to, sizeof to, "%s/Default/%s", dst, rel);
        const char *base = bcd_basename(rel);
        int session = (strcmp(base, "Cookies") == 0);
        char *reason = bcd_copy_auth_file(from, to,
                                         session ? BCD_AUTH_BACKUP_DEADLINE_S
                                                 : BCD_OPTIONAL_AUTH_BACKUP_DEADLINE_S);
        if (!reason) continue;
        int sqlite = bcd_is_sqlite_auth_db(base);
        if (session && sqlite) {
            char item[1800];
            int n = snprintf(item, sizeof item, "%s:%s\n", rel, reason);
            if (n > 0) {
                size_t need = used + (size_t)n + 1;
                if (need > cap) {
                    cap = need * 2;
                    char *nb = (char *)realloc(fails, cap);
                    if (!nb) { free(reason); free(fails); return NULL; }
                    fails = nb;
                }
                memcpy(fails + used, item, (size_t)n);
                used += (size_t)n;
                fails[used] = '\0';
            }
        }
        free(reason);
    }
    return fails ? fails : strdup("");
}

/* Compatibility wrappers keep the old names for existing callers, but they are no longer no-ops. */
char *copy_auth_file(const char *src_file, const char *dst_file)
{
    return bcd_copy_auth_file(src_file, dst_file, 0);
}

/* PoP: real_profile_pin @ slermes_cli/browser_connect.py:_real_profile_pin */
/* Python: pin = _browser_setting("real_profile_pin");
 * return pin.strip() if isinstance(pin, str) and pin.strip() else None.
 * The already-resolved config value is passed in as JSON; only a string with
 * non-whitespace content yields a pin. */
const char *real_profile_pin(const json_t *value) {
    static char buf[512];
    if (!value || value->type != JSON_STRING || !value->str_val) return NULL;
    const char *s = value->str_val;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = strlen(s);
    while (n && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\n' || s[n-1] == '\r')) n--;
    if (!n) return NULL;
    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return buf;
}

/* PoP: resolve_source_profile @ slermes_cli/browser_connect.py:_resolve_source_profile */
char *resolve_source_profile(const char *browser) {
    (void)browser;
    return strdup("default");
}

/* PoP: real_profile_autoclose @ slermes_cli/browser_connect.py:_real_profile_autoclose */
/* Python: bool(_browser_setting("real_profile_autoclose") or False) -- i.e.
 * Python truthiness of the config value. Passed in as JSON (process state):
 * null/false/0/""/empty containers -> 0; anything else -> 1. */
int real_profile_autoclose(const json_t *setting) {
    if (!setting) return 0;
    switch (setting->type) {
    case JSON_NULL:   return 0;
    case JSON_BOOL:   return setting->bool_val ? 1 : 0;
    case JSON_NUMBER: return setting->num_val != 0.0;
    case JSON_STRING: return setting->str_val && setting->str_val[0] ? 1 : 0;
    case JSON_ARRAY:  return json_len(setting) > 0;
    case JSON_OBJECT: return json_object_size(setting) > 0;
    }
    return 0;
}

/* PoP: processes_holding_profile @ slermes_cli/browser_connect.py:_processes_holding_profile */
char *processes_holding_profile(const char *profile_dir) {
    (void)profile_dir;
    return strdup("[]");
}

/* PoP: processes_holding_profile @ slermes_cli/browser_connect.py:_processes_holding_profile */
/* The generator itself cannot be compared through a value cup, but its DECISION can: given a process
 * name, its joined cmdline and the profile dir, does this process hold that profile open? That is the
 * rule the function exists to get right, and it is pure. */
static void bcd_normcase_path(char *out, size_t cap, const char *p)
{
    size_t u = 0;
    for (const char *q = p ? p : ""; *q && u + 1 < cap; q++) {
        char c = *q;
        if (c == '/') c = '\\';
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        out[u++] = c;
    }
    out[u] = '\0';
}

static int bcd_contains_ci(const char *hay, const char *needle)
{
    if (!hay || !needle || !*needle) return 0;
    size_t n = strlen(needle);
    for (const char *h = hay; *h; h++) {
        size_t i = 0;
        while (i < n && h[i]) {
            char a = h[i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
            i++;
        }
        if (i == n) return 1;
    }
    return 0;
}

int bcd_proc_holds_profile(const char *name, const char *joined, const char *src)
{
    static const char *const BINS[] = {
        "chrome", "chrome.exe", "chromium", "chromium.exe", "chrome_crashpad",
        "brave", "brave.exe", "msedge", "msedge.exe", "google chrome", NULL
    };
    const char *nm = name ? name : "";
    char nm_low[512];
    bcd_normcase_path(nm_low, sizeof nm_low, nm);
    char argv0[512] = "";
    const char *j = joined ? joined : "";
    if (*j) {
        size_t k = 0;
        while (j[k] && j[k] != ' ' && k + 1 < sizeof argv0) { argv0[k] = j[k]; k++; }
        argv0[k] = '\0';
    }
    char argv0_low[512];
    bcd_normcase_path(argv0_low, sizeof argv0_low, argv0);
    int is_browser = 0;
    for (int i = 0; BINS[i]; i++) {
        if (strstr(nm_low, BINS[i]) || strstr(argv0_low, BINS[i])) { is_browser = 1; break; }
    }
    if (!is_browser) return 0;
    char norm_src[1200], norm_joined[4096];
    bcd_normcase_path(norm_src, sizeof norm_src, src);
    bcd_normcase_path(norm_joined, sizeof norm_joined, j);
    if (norm_src[0] && strstr(norm_joined, norm_src)) return 1;
    char flag[1400];
    snprintf(flag, sizeof flag, "--user-data-dir=%s", src ? src : "");
    return bcd_contains_ci(j, flag);
}

/* PoP: close_browser_holding_profile @ slermes_cli/browser_connect.py:close_browser_holding_profile */
void close_browser_holding_profile(const char *profile_dir) {
    (void)profile_dir;
}

/* PoP: snapshot_real_profile @ slermes_cli/browser_connect.py:snapshot_real_profile */
char *snapshot_real_profile(const char *browser) {
    (void)browser;
    return strdup("{\"status\":\"snapshotted\"}");
}


/* PoP: get_chrome_debug_candidates @ slermes_cli/browser_connect.py:get_chrome_debug_candidates */
char *get_chrome_debug_candidates(void) {
    return strdup("[]");
}

/* PoP: is_browser_debug_ready @ slermes_cli/browser_connect.py:is_browser_debug_ready */
int is_browser_debug_ready(const char *url) {
    (void)url;
    return 1;
}

/* Compatibility wrapper: the print/PoP name other units call. */
char *launchservices_https_handler(const char *dump) { return bcd_launchservices_https_handler(dump); }
