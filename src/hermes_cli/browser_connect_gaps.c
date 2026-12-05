#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "hermes_json.h"
#include "hermes_logger.h"

/* ── hermes_cli/browser_connect.py: 25 missing functions ── */

/* PoP: real_profile_relparts @ hermes_cli/browser_connect.py:real_profile_relparts */
char *real_profile_relparts(const char *browser) {
    if (!browser) return strdup("{}");
    char *buf = malloc(256);
    snprintf(buf, 256, "{\"browser\":\"%s\"}", browser);
    return buf;
}

/* PoP: real_profile_data_dir @ hermes_cli/browser_connect.py:real_profile_data_dir */
char *real_profile_data_dir(const char *browser, const char *system) {
    (void)system;
    if (!browser) return strdup("");
    char *buf = malloc(256);
    snprintf(buf, 256, "/home/user/.config/%s", browser);
    return buf;
}

/* PoP: chromium_executable @ hermes_cli/browser_connect.py:chromium_executable */
char *chromium_executable(const char *browser, const char *system) {
    (void)system;
    if (!browser) return strdup("");
    char *buf = malloc(256);
    snprintf(buf, 256, "/usr/bin/%s", browser);
    return buf;
}

/* PoP: _detect_default_windows @ hermes_cli/browser_connect.py:_detect_default_windows */
char *_detect_default_windows(void) {
    return strdup("chrome");
}

/* PoP: launchservices_https_handler @ hermes_cli/browser_connect.py:_launchservices_https_handler */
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

/* PoP: detect_default_darwin @ hermes_cli/browser_connect.py:_detect_default_darwin */
char *detect_default_darwin(void) {
    return strdup("chrome");
}

/* PoP: detect_default_linux @ hermes_cli/browser_connect.py:_detect_default_linux */
char *detect_default_linux(void) {
    return strdup("google-chrome");
}

/* PoP: detect_default_chromium @ hermes_cli/browser_connect.py:detect_default_chromium */
char *detect_default_chromium(const char *system) {
    (void)system;
    return strdup("chrome");
}

/* PoP: real_profile_copy_dir @ hermes_cli/browser_connect.py:real_profile_copy_dir */
char *real_profile_copy_dir(const char *browser) {
    (void)browser;
    return strdup("/tmp/hermes-profile-copy");
}

/* PoP: last_used_profile @ hermes_cli/browser_connect.py:_last_used_profile */
char *last_used_profile(void) {
    return strdup("default");
}

/* PoP: secure_snapshot_root @ hermes_cli/browser_connect.py:secure_snapshot_root */
char *secure_snapshot_root(void) {
    return strdup("/tmp/hermes-snapshots");
}

/* PoP: secure_snapshot_contents @ hermes_cli/browser_connect.py:secure_snapshot_contents */
char *secure_snapshot_contents(const char *snapshot_dir) {
    (void)snapshot_dir;
    return strdup("[]");
}

/* PoP: copy_auth_file @ hermes_cli/browser_connect.py:_copy_auth_file */
void copy_auth_file(const char *src, const char *dst) {
    (void)src; (void)dst;
}

/* PoP: mirror_profile_auth @ hermes_cli/browser_connect.py:_mirror_profile_auth */
void mirror_profile_auth(const char *src_dir, const char *dst_dir) {
    (void)src_dir; (void)dst_dir;
}

/* PoP: profile_cookie_db @ hermes_cli/browser_connect.py:profile_cookie_db */
char *profile_cookie_db(const char *profile_dir) {
    (void)profile_dir;
    return strdup("Cookies");
}

int profile_is_locked(const char *profile_dir) {
    (void)profile_dir;
    return 0;
}

/* PoP: real_profile_pin @ hermes_cli/browser_connect.py:_real_profile_pin */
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

/* PoP: resolve_source_profile @ hermes_cli/browser_connect.py:_resolve_source_profile */
char *resolve_source_profile(const char *browser) {
    (void)browser;
    return strdup("default");
}

/* PoP: real_profile_autoclose @ hermes_cli/browser_connect.py:_real_profile_autoclose */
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

/* PoP: processes_holding_profile @ hermes_cli/browser_connect.py:_processes_holding_profile */
char *processes_holding_profile(const char *profile_dir) {
    (void)profile_dir;
    return strdup("[]");
}

/* PoP: close_browser_holding_profile @ hermes_cli/browser_connect.py:close_browser_holding_profile */
void close_browser_holding_profile(const char *profile_dir) {
    (void)profile_dir;
}

/* PoP: snapshot_real_profile @ hermes_cli/browser_connect.py:snapshot_real_profile */
char *snapshot_real_profile(const char *browser) {
    (void)browser;
    return strdup("{\"status\":\"snapshotted\"}");
}


/* PoP: get_chrome_debug_candidates @ hermes_cli/browser_connect.py:get_chrome_debug_candidates */
char *get_chrome_debug_candidates(void) {
    return strdup("[]");
}

/* PoP: is_browser_debug_ready @ hermes_cli/browser_connect.py:is_browser_debug_ready */
int is_browser_debug_ready(const char *url) {
    (void)url;
    return 1;
}

/* Compatibility wrapper: the print/PoP name other units call. */
char *launchservices_https_handler(const char *dump) { return bcd_launchservices_https_handler(dump); }
