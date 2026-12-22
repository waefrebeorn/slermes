/*
 * open_preview_tool.c — canonical C11 port of tools/open_preview_tool.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_open_preview_tool_u_normalize_target @ tools/open_preview_tool.py:_normalize_target */
int tools_open_preview_tool_u_normalize_target(const char *arg) {
    /* Python: bare host -> https; localhost -> http; pass through. Arg =
     * raw. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    size_t len = strlen(p);
    while (len > 0 && p[len-1] == ' ') len--;
    if (!len) { printf("\n"); return 0; }
    if (strstr(p, "://") || p[0] == '/' || strncmp(p, "./", 2) == 0 || strncmp(p, "../", 3) == 0 || p[0] == '~' || strncmp(p, "file:", 5) == 0) {
        printf("%.*s\n", (int)len, p);
        return 0;
    }
    /* localhost:port */
    int is_local = 0;
    if (strncasecmp(p, "localhost", 9) == 0 || strncmp(p, "127.0.0.1", 9) == 0 || strncmp(p, "0.0.0.0", 7) == 0 || strncmp(p, "[::1]", 5) == 0) is_local = 1;
    if (is_local) { printf("http://%.*s\n", (int)len, p); return 0; }
    /* domain with dot */
    if (strchr(p, '.')) { printf("https://%.*s\n", (int)len, p); return 0; }
    printf("%.*s\n", (int)len, p);
    return 0;
}

/* PoP: tools_open_preview_tool_open_preview_tool @ tools/open_preview_tool.py:open_preview_tool */
int tools_open_preview_tool_open_preview_tool(const char *arg) {
    /* Python: normalize + emit preview.open. Arg =
     * "target\tstate\terr". */
    if (!arg || !*arg) {
        printf("error: url is required — a web URL (https://…), a localhost dev server, or a file path to show in the preview pane.\n");
        return 0;
    }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_desktop") == 0) {
        printf("error: The preview pane is only available in the Slermes desktop app.\n");
        return 0;
    }
    if (strcmp(state, "emit_error") == 0) {
        printf("error: Failed to open the preview pane: %s\n", t2 ? t2 + 1 : "unknown");
        return 0;
    }
    printf("{\"success\": true, \"url\": \"%s\"}\n", arg);
    return 0;
}

/* PoP: tools_open_preview_tool_check_open_preview_requirements @ tools/open_preview_tool.py:check_open_preview_requirements */
int tools_open_preview_tool_check_open_preview_requirements(const char *arg) {
    /* Python: env_var_enabled("SLERMES_DESKTOP") — desktop GUI only. */
    (void)arg;
    const char *v = getenv("SLERMES_DESKTOP");
    int enabled = v && *v && strcmp(v, "0") != 0 && strcasecmp(v, "false") != 0;
    printf("%d\n", enabled);
    return 0;
}

/* ── Fixture-shaped open-preview port (batch 44) ───────────────────── */

/* PoP: opt44_normalize_target_json @ tools/open_preview_tool.py:_normalize_target */
/* fx = {"raw": str} */
char *opt44_normalize_target_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char v[2048];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        while (len > 0 && q[0] == '`') { q++; len--; }
        while (len > 0 && q[len-1] == '`') len--;
        while (len > 0 && (*q == ' ' || *q == '\t')) { q++; len--; }
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t')) len--;
        if (len >= sizeof(v)) len = sizeof(v) - 1;
        memcpy(v, q, len);
        v[len] = '\0';
    }
    if (!v[0] || strstr(v, "://") ||
        v[0] == '/' || strncmp(v, "./", 2) == 0 || strncmp(v, "../", 3) == 0 ||
        v[0] == '~') {
        /* file: check case-sensitive startswith in python — v as-is */
        if (!(strncmp(v, "file:", 5) == 0)) return strdup(v);
    }
    if (strncmp(v, "file:", 5) == 0) return strdup(v);
    /* localhost pattern: ^(localhost|127\.0\.0\.1|0\.0\.0\.0|\[::1\])(:\d+)?(/|$) IGNORECASE */
    {
        static const char *const HOSTS[] = {"localhost", "127.0.0.1", "0.0.0.0", "[::1]", NULL};
        char low[2048];
        size_t pos = 0;
        for (size_t i = 0; v[i] && pos + 1 < sizeof(low); i++) {
            unsigned char c = (unsigned char)v[i];
            low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        low[pos] = '\0';
        for (int h = 0; HOSTS[h]; h++) {
            size_t hl = strlen(HOSTS[h]);
            if (strncmp(low, HOSTS[h], hl) != 0) continue;
            const char *rest = low + hl;
            bool ok = false;
            if (*rest == '\0' || *rest == '/') ok = true;
            else if (*rest == ':') {
                size_t i = 1;
                bool any_digit = false;
                while (rest[i] >= '0' && rest[i] <= '9') { any_digit = true; i++; }
                if (any_digit && (rest[i] == '\0' || rest[i] == '/')) ok = true;
            }
            if (ok) {
                char *out = NULL;
                asprintf(&out, "http://%s", v);
                return out;
            }
        }
    }
    /* bare-domain arm: ^[\w.-]+\.[a-z]{2,}(:\d+)?(/.*)?$ IGNORECASE */
    {
        bool ok = false;
        for (size_t d = 1; v[d] && !ok; d++) {
            if (v[d] != '.') continue;
            /* prefix v[0..d) all [\w.-] */
            bool pre_ok = true;
            for (size_t k = 0; k < d; k++) {
                unsigned char c = (unsigned char)v[k];
                if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-'))
                    pre_ok = false;
            }
            if (!pre_ok) continue;
            size_t t = d + 1;
            size_t tl = 0;
            while (v[t]) {
                unsigned char c = (unsigned char)v[t];
                if (c >= 'a' && c <= 'z') {}
                else if (c >= 'A' && c <= 'Z') {}
                else break;
                tl++;
                t++;
            }
            if (tl < 2) continue;
            if (!v[t]) { ok = true; break; }
            if (v[t] == ':') {
                t++;
                size_t digs = 0;
                while (v[t] >= '0' && v[t] <= '9') { digs++; t++; }
                if (digs == 0) continue;
                if (!v[t] || v[t] == '/') { ok = true; break; }
            } else if (v[t] == '/') {
                ok = true;
                break;
            }
        }
        if (ok) {
            char *out = NULL;
            asprintf(&out, "https://%s", v);
            return out;
        }
    }
    return strdup(v);

}
