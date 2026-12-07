/* base_cores.c — measured cores for gateway/platforms/base.py helpers.
 * C11, minimal includes. See watercup gates real__gateway_platforms_base_py__*. */
#define _GNU_SOURCE
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"

/* _error_blob: lowercased "error_text str(exc) ClassName" join. */
char *gw_error_blob_core(const char *error_text, const char *exc_str,
                         const char *exc_class) {
    char buf[8192];
    buf[0] = '\0';
    const char *parts[3];
    parts[0] = error_text && *error_text ? error_text : NULL;
    parts[1] = exc_str && *exc_str ? exc_str : NULL;
    parts[2] = exc_class && *exc_class ? exc_class : NULL;
    for (int i = 0; i < 3; i++) {
        if (!parts[i]) continue;
        if (*buf) strncat(buf, " ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, parts[i], sizeof(buf) - strlen(buf) - 1);
    }
    for (size_t i = 0; buf[i]; i++) buf[i] = (char)tolower((unsigned char)buf[i]);
    return strdup(buf);
}

static int gw_contains(const char *hay, const char *needle) {
    return hay && needle && strstr(hay, needle) != NULL;
}

static int gw_any_in(const char *blob, const char *const *needles, int n) {
    for (int i = 0; i < n; i++)
        if (gw_contains(blob, needles[i])) return 1;
    return 0;
}

/* classify_send_error over the blob (LIVE ordered classifiers). */
const char *gw_classify_send_error_core(const char *blob) {
    static const char *too_long[] = {"message_too_long", "too long", "message is too long"};
    if (gw_any_in(blob, too_long, 3)) return "too_long";
    {
        static const char *bf1[] = {"can't parse entities", "cant parse entities",
                                    "can't find end", "unsupported start tag"};
        if (gw_any_in(blob, bf1, 4) ||
            (gw_contains(blob, "entity") && gw_contains(blob, "parse")) ||
            (gw_contains(blob, "bad request") && gw_contains(blob, "entit")))
            return "bad_format";
    }
    {
        static const char *fb[] = {"forbidden", "bot was blocked", "blocked by the user",
                                   "user is deactivated", "not enough rights",
                                   "have no rights", "not a member"};
        if (gw_any_in(blob, fb, 7)) return "forbidden";
    }
    {
        static const char *nf[] = {"chat not found", "message to edit not found",
                                   "message to reply not found", "thread not found",
                                   "topic_deleted", "message_id_invalid"};
        if (gw_any_in(blob, nf, 6)) return "not_found";
    }
    {
        static const char *rl[] = {"flood", "too many requests", "retry after", "rate limit"};
        if (gw_any_in(blob, rl, 4)) return "rate_limited";
    }
    {
        static const char *tr[] = {"connecterror", "connectionerror", "connectionreset",
                                   "connectionrefused", "connecttimeout", "network",
                                   "broken pipe", "remotedisconnected", "eoferror"};
        if (gw_any_in(blob, tr, 9)) return "transient";
    }
    return "unknown";
}

/* _platform_name: str(value or "").lower() */
void gw_platform_name_core(const char *value, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    const char *v = value ? value : "";
    size_t n = 0;
    while (v[n] && n < out_size - 1) {
        out[n] = (char)tolower((unsigned char)v[n]);
        n++;
    }
    out[n] = '\0';
}

/* UTF-16 code-unit length of the first n codepoints of s (s is UTF-8). */
static long long gw_utf16_len_prefix(const char *s, long long ncp) {
    long long units = 0;
    long long seen = 0;
    for (size_t i = 0; s[i] && seen < ncp;) {
        unsigned char c = (unsigned char)s[i];
        int adv = (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
                  : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        unsigned int cp = c;
        if (adv == 4 && s[i + 1] && s[i + 2] && s[i + 3]) {
            cp = ((c & 0x07) << 18) | (((unsigned char)s[i + 1] & 0x3F) << 12) |
                 (((unsigned char)s[i + 2] & 0x3F) << 6) | ((unsigned char)s[i + 3] & 0x3F);
        }
        units += cp >= 0x10000 ? 2 : 1;
        i += adv;
        seen++;
    }
    return units;
}

long long gw_utf16_len_core(const char *s) {
    if (!s) return 0;
    long long units = 0;
    for (size_t i = 0; s[i];) {
        unsigned char c = (unsigned char)s[i];
        int adv = (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
                  : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        unsigned int cp = c;
        if (adv == 4 && s[i + 1] && s[i + 2] && s[i + 3]) {
            cp = ((c & 0x07) << 18) | (((unsigned char)s[i + 1] & 0x3F) << 12) |
                 (((unsigned char)s[i + 2] & 0x3F) << 6) | ((unsigned char)s[i + 3] & 0x3F);
        }
        units += cp >= 0x10000 ? 2 : 1;
        i += adv;
    }
    return units;
}

/* _custom_unit_to_cp with utf16 len_fn (binary search over codepoints). */
long long gw_custom_unit_utf16_core(const char *s, long long budget) {
    if (!s) return 0;
    long long total_cp = 0;
    for (size_t i = 0; s[i];) {
        unsigned char c = (unsigned char)s[i];
        i += (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
             : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        total_cp++;
    }
    if (gw_utf16_len_prefix(s, total_cp) <= budget) return total_cp;
    long long lo = 0, hi = total_cp;
    while (lo < hi) {
        long long mid = lo + (hi - lo + 1) / 2;
        if (gw_utf16_len_prefix(s, mid) <= budget)
            lo = mid;
        else
            hi = mid - 1;
    }
    return lo;
}

/* _prefix_within_utf16_limit: prefix by codepoints, byte-copied. */
void gw_prefix_utf16_core(const char *s, long long limit, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!s) return;
    long long ncp = gw_custom_unit_utf16_core(s, limit);
    size_t bytes = 0;
    long long seen = 0;
    while (s[bytes] && seen < ncp) {
        unsigned char c = (unsigned char)s[bytes];
        bytes += (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
                 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        seen++;
    }
    if (bytes >= out_size) bytes = out_size - 1;
    memcpy(out, s, bytes);
    out[bytes] = '\0';
}

int gw_is_timeout_error_core(const char *error) {
    if (!error) return 0;
    char low[4096];
    size_t n = strlen(error);
    if (n >= sizeof(low)) n = sizeof(low) - 1;
    for (size_t i = 0; i < n; i++) low[i] = (char)tolower((unsigned char)error[i]);
    low[n] = '\0';
    return (strstr(low, "timed out") || strstr(low, "readtimeout") ||
            strstr(low, "writetimeout")) ? 1 : 0;
}

char *gw_merge_caption_core(const char *existing, const char *new_text) {
    if (!existing || !*existing) return strdup(new_text ? new_text : "");
    /* strip new_text for comparison */
    char trimmed[8192];
    const char *nt = new_text ? new_text : "";
    size_t tn = strlen(nt);
    if (tn >= sizeof(trimmed)) tn = sizeof(trimmed) - 1;
    memcpy(trimmed, nt, tn);
    trimmed[tn] = '\0';
    char *s = trimmed;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t L = strlen(s);
    while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
    /* split existing on blank lines, strip each, compare */
    char *copy = strdup(existing);
    if (!copy) return strdup(new_text ? new_text : "");
    char *save = NULL;
    for (char *tok = strtok_r(copy, "\n", &save); tok; tok = strtok_r(NULL, "\n", &save)) {
        /* strtok_r with \n delimiter loses blank-line structure; use manual scan instead below */
        (void)tok;
        break;
    }
    free(copy);
    /* manual blank-line split */
    const char *p = existing;
    int found = 0;
    while (*p) {
        const char *sep = strstr(p, "\n\n");
        size_t seglen = sep ? (size_t)(sep - p) : strlen(p);
        const char *q = p;
        size_t qlen = seglen;
        while (qlen > 0 && isspace((unsigned char)*q)) { q++; qlen--; }
        while (qlen > 0 && isspace((unsigned char)q[qlen - 1])) qlen--;
        if (qlen == strlen(s) && strncmp(q, s, qlen) == 0) found = 1;
        if (!sep) break;
        p = sep + 2;
    }
    if (found) return strdup(existing);
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s\n\n%s", existing, new_text ? new_text : "");
    /* strip() whole result */
    char *r = strdup(buf);
    if (!r) return r;
    char *st = r;
    while (*st && isspace((unsigned char)*st)) st++;
    size_t rl = strlen(st);
    while (rl > 0 && isspace((unsigned char)st[rl - 1])) st[--rl] = '\0';
    if (st != r) memmove(r, st, strlen(st) + 1);
    return r;
}

void gw_normalize_tag_path_core(const char *raw, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    const char *path = raw ? raw : "";
    while (*path && isspace((unsigned char)*path)) path++;
    size_t len = strlen(path);
    while (len > 0 && isspace((unsigned char)path[len - 1])) len--;
    char buf[4096];
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, path, len);
    buf[len] = '\0';
    if (len >= 2 && buf[0] == buf[len - 1] &&
        (buf[0] == '`' || buf[0] == '"' || buf[0] == '\'')) {
        memmove(buf, buf + 1, len - 2);
        buf[len - 2] = '\0';
        len -= 2;
        while (len > 0 && isspace((unsigned char)*buf)) {
            memmove(buf, buf + 1, len);
            len--;
        }
        while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
    }
    while (len > 0 && (buf[0] == '`' || buf[0] == '"' || buf[0] == '\'')) {
        memmove(buf, buf + 1, len);
        len--;
    }
    while (len > 0 && strchr("`\"',.;:)}]", buf[len - 1])) buf[--len] = '\0';
    snprintf(out, out_size, "%s", buf);
}

int gw_lacks_deliverable_ext_core(const char *path) {
    static const char *exts[] = {
        ".png", ".jpg", ".jpeg", ".gif", ".webp", ".bmp", ".tiff", ".svg",
        ".mp4", ".mov", ".avi", ".mkv", ".webm", ".3gp",
        ".mp3", ".m2a", ".wav", ".ogg", ".opus", ".m4a", ".flac",
        ".pdf", ".docx", ".doc", ".odt", ".rtf", ".txt", ".md", ".epub",
        ".xlsx", ".xls", ".ods", ".csv", ".tsv", ".json", ".xml", ".yaml", ".yml",
        ".kmz", ".kml", ".geojson", ".gpx",
        ".pptx", ".ppt", ".odp", ".key",
        ".zip", ".tar", ".gz", ".tgz", ".bz2", ".xz", ".7z", ".rar", ".apk", ".ipa",
        ".html", ".htm", NULL};
    if (!path) return 1;
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char *dot = strrchr(base, '.');
    if (!dot || dot == base) return 1;
    char ext[32];
    size_t n = strlen(dot);
    if (n >= sizeof(ext)) return 1;
    for (size_t i = 0; i < n; i++) ext[i] = (char)tolower((unsigned char)dot[i]);
    ext[n] = '\0';
    for (int i = 0; exts[i]; i++)
        if (strcmp(ext, exts[i]) == 0) return 0;
    return 1;
}

double gw_human_delay_core(int has_bounds, double lo_ms, double hi_ms,
                           double uniform_result) {
    if (!has_bounds) return 0.0;
    (void)lo_ms;
    (void)hi_ms;
    return uniform_result;
}

const char *gw_unwrap_ephemeral_core(int is_ephemeral, long long ttl_resolved,
                                     int delete_overridden) {
    static char buf[512];
    if (!is_ephemeral) return "plain|0";
    long long ttl = ttl_resolved;
    if (ttl > 0 && !delete_overridden) ttl = 0;
    snprintf(buf, sizeof(buf), "eph|%lld", ttl);
    return buf;
}

/* _truncate_preview: text[:budget] + suffix when len(text) > budget (codepoints). */
void gw_truncate_preview_core(const char *text, long long budget,
                              const char *suffix, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    const char *s = text ? text : "";
    long long cps = 0;
    for (size_t i = 0; s[i];) {
        unsigned char c = (unsigned char)s[i];
        i += (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
             : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        cps++;
    }
    if (cps <= budget) {
        snprintf(out, out_size, "%s", s);
        return;
    }
    size_t bytes = 0;
    long long seen = 0;
    while (s[bytes] && seen < budget) {
        unsigned char c = (unsigned char)s[bytes];
        bytes += (c & 0x80) == 0 ? 1 : (c & 0xE0) == 0xC0 ? 2
                 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        seen++;
    }
    if (bytes >= out_size) bytes = out_size - 1;
    memcpy(out, s, bytes);
    out[bytes] = '\0';
    strncat(out, suffix ? suffix : "...", out_size - strlen(out) - 1);
}
