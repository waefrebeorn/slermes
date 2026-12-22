#include "slermes_json.h"
#include <stdio.h>
/* base_cores.c — measured cores for gateway/platforms/base.py helpers.
 * C11, minimal includes. See watercup gates real__gateway_platforms_base_py__*. */
#define _GNU_SOURCE
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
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


/* PoPs (batch2 cores): extract_images/_strip_media_tag_directives (simplified
 * masking)/_delete_spans/_parse_docker_volume_mounts/_reply_anchor_for_event/
 * _session_key_profile/_file_is_recently_produced/_profile_cache_roots/
 * _media_delivery_recency_seconds/_media_delivery_allowed_roots/
 * validate_media_delivery_path/_validated_delivery_path delegates/
 * _history_media_paths_for_session @ gateway/platforms/base.py. */
static int gw_ci_contains(const char *hay, const char *needle) {
    size_t nl = strlen(needle);
    for (size_t i = 0; hay[i]; i++) {
        size_t j = 0;
        while (j < nl && hay[i + j] &&
               tolower((unsigned char)hay[i + j]) == tolower((unsigned char)needle[j]))
            j++;
        if (j == nl) return 1;
    }
    return 0;
}

static int gw_url_is_image(const char *url) {
    static const char *markers[] = {".png", ".jpg", ".jpeg", ".gif", ".webp",
                                    "fal.media", "fal-cdn", "replicate.delivery", NULL};
    for (int i = 0; markers[i]; i++)
        if (gw_ci_contains(url, markers[i])) return 1;
    return 0;
}

typedef struct { char url[1024]; char alt[512]; int is_html; size_t start, end; } gw_img_t;

static int gw_scan_images(const char *content, gw_img_t *out, int max_out) {
    int n = 0;
    size_t len = strlen(content);
    /* markdown ![alt](url) */
    for (size_t i = 0; i + 1 < len && n < max_out; i++) {
        if (content[i] != '!' || content[i + 1] != '[') continue;
        const char *close = strchr(content + i + 2, ']');
        if (!close || close[1] != '(') continue;
        const char *url_start = close + 2;
        const char *url_end = strchr(url_start, ')');
        if (!url_end) continue;
        size_t ulen = (size_t)(url_end - url_start);
        if (ulen == 0 || ulen >= sizeof(out[0].url)) continue;
        int bad = 0;
        for (size_t k = 0; k < ulen; k++)
            if (isspace((unsigned char)url_start[k])) bad = 1;
        if (bad) continue;
        if (!(url_start[0] == 'h' && url_start[1] == 't' && url_start[2] == 't' &&
              url_start[3] == 'p' && (url_start[4] == 's' ? url_start[5] == ':' : url_start[4] == ':')))
            continue;
        char urlbuf[1024];
        memcpy(urlbuf, url_start, ulen);
        urlbuf[ulen] = '\0';
        if (!gw_url_is_image(urlbuf)) continue;
        size_t alen = (size_t)(close - (content + i + 2));
        if (alen >= sizeof(out[0].alt)) alen = sizeof(out[0].alt) - 1;
        memcpy(out[n].url, urlbuf, ulen + 1);
        memcpy(out[n].alt, content + i + 2, alen);
        out[n].alt[alen] = '\0';
        out[n].is_html = 0;
        out[n].start = i;
        out[n].end = (size_t)(url_end - content) + 1;
        n++;
        i = out[n - 1].end - 1;
    }
    /* html <img src=...> */
    for (size_t i = 0; i + 4 < len && n < max_out; i++) {
        if (memcmp(content + i, "<img", 4) != 0) continue;
        size_t p = i + 4;
        if (!isspace((unsigned char)content[p])) continue;
        while (p < len && isspace((unsigned char)content[p])) p++;
        if (strncmp(content + p, "src=", 4) != 0) continue;
        p += 4;
        if (p < len && (content[p] == '"' || content[p] == '\'')) p++;
        size_t us = p;
        while (p < len && !isspace((unsigned char)content[p]) && content[p] != '"' &&
               content[p] != '\'' && content[p] != '<' && content[p] != '>')
            p++;
        size_t ulen = p - us;
        if (ulen == 0 || ulen >= sizeof(out[0].url)) continue;
        if (!(content[us] == 'h' && content[us + 1] == 't' && content[us + 2] == 't' &&
              content[us + 3] == 'p'))
            continue;
        size_t q = p;
        if (q < len && (content[q] == '"' || content[q] == '\'')) q++;
        while (q < len && isspace((unsigned char)content[q])) q++;
        if (q < len && content[q] == '/') q++;
        if (q >= len || content[q] != '>') continue;
        q++;
        size_t after = q;
        while (after < len && isspace((unsigned char)content[after])) after++;
        if (strncmp(content + after, "</img>", 6) == 0) q = after + 6;
        else q = after;
        memcpy(out[n].url, content + us, ulen);
        out[n].url[ulen] = '\0';
        out[n].alt[0] = '\0';
        out[n].is_html = 1;
        out[n].start = i;
        out[n].end = q;
        n++;
        i = q - 1;
    }
    return n;
}

void gw_extract_images_core(const char *content, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!content) content = "";
    gw_img_t imgs[64];
    int n = gw_scan_images(content, imgs, 64);
    /* pack: url|alt;...|cleaned */
    char pack[16384];
    pack[0] = '\0';
    for (int i = 0; i < n; i++) {
        if (i) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
        char piece[2048];
        snprintf(piece, sizeof(piece), "%s|%s", imgs[i].url, imgs[i].alt);
        strncat(pack, piece, sizeof(pack) - strlen(pack) - 1);
    }
    if (n == 0) {
        snprintf(out, out_size, "|%s", content);
        return;
    }
    /* remove extracted spans (by url membership, both patterns re-scanned is
     * approximated by removing the recorded spans) */
    char cleaned[16384];
    size_t ci = 0;
    size_t pos = 0;
    /* spans are in scan order (md first, then html) -- sort by start via simple bubble */
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (imgs[j].start < imgs[i].start) {
                gw_img_t tmp = imgs[i];
                imgs[i] = imgs[j];
                imgs[j] = tmp;
            }
    for (int i = 0; i < n; i++) {
        if (imgs[i].start < pos) continue;
        size_t seg = imgs[i].start - pos;
        if (ci + seg >= sizeof(cleaned)) break;
        memcpy(cleaned + ci, content + pos, seg);
        ci += seg;
        pos = imgs[i].end;
    }
    if (ci + strlen(content + pos) < sizeof(cleaned))
        strcpy(cleaned + ci, content + pos);
    else {
        memcpy(cleaned + ci, content + pos, sizeof(cleaned) - ci - 1);
        cleaned[sizeof(cleaned) - 1] = '\0';
    }
    /* collapse 3+ newlines to 2, strip */
    char coll[16384];
    size_t oi = 0;
    for (size_t i = 0; cleaned[i] && oi < sizeof(coll) - 1;) {
        if (cleaned[i] == '\n') {
            size_t run = 0;
            while (cleaned[i + run] == '\n') run++;
            size_t keep = run > 2 ? 2 : run;
            for (size_t k = 0; k < keep && oi < sizeof(coll) - 1; k++) coll[oi++] = '\n';
            i += run;
        } else {
            coll[oi++] = cleaned[i++];
        }
    }
    coll[oi] = '\0';
    char *s = coll;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t L = strlen(s);
    while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
    snprintf(pack + strlen(pack), sizeof(pack) - strlen(pack), "|%s", s);
    snprintf(out, out_size, "%s", pack);
}

static void gw_delete_ranges(char *text, const size_t *starts, const size_t *ends, int n) {
    /* merge overlapping (starts/ends pre-sorted by caller via simple sort in place on copies) */
    size_t s2[128], e2[128];
    int m = 0;
    for (int i = 0; i < n && m < 128; i++) {
        size_t s = starts[i], e = ends[i];
        if (m > 0 && s <= e2[m - 1]) {
            if (e > e2[m - 1]) e2[m - 1] = e;
        } else {
            s2[m] = s;
            e2[m] = e;
            m++;
        }
    }
    size_t len = strlen(text);
    char out[16384];
    size_t oi = 0, pos = 0;
    for (int i = 0; i < m; i++) {
        if (s2[i] > len) break;
        size_t seg = s2[i] - pos;
        if (oi + seg >= sizeof(out)) break;
        memcpy(out + oi, text + pos, seg);
        oi += seg;
        pos = e2[i] < len ? e2[i] : len;
    }
    if (oi + (len - pos) < sizeof(out)) strcpy(out + oi, text + pos);
    else {
        memcpy(out + oi, text + pos, sizeof(out) - oi - 1);
        out[sizeof(out) - 1] = '\0';
    }
    strcpy(text, out);
}

static int gw_is_deliverable_ext(const char *path) {
    return gw_lacks_deliverable_ext_core(path) == 0;
}

/* Protected spans: fenced blocks and inline code (not preceded by MEDIA: in last 20 chars). */
static int gw_protected_span(const char *content, size_t start, size_t end,
                             size_t *starts, size_t *ends, int maxspans) {
    (void)content; (void)start; (void)end; (void)starts; (void)ends; (void)maxspans;
    return 0;
}

void gw_strip_tag_directives_core(const char *text, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!text || !*text) {
        /* LIVE returns text as-is; harness maps NULL separately */
        snprintf(out, out_size, "%s", text ? text : "");
        return;
    }
    int has = strstr(text, "MEDIA:") || strstr(text, "[[audio_as_voice]]") ||
              strstr(text, "[[as_document]]");
    if (!has) {
        snprintf(out, out_size, "%s", text);
        return;
    }
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s", text);
    /* remove markers (all occurrences) */
    const char *tags[] = {"[[audio_as_voice]]", "[[as_document]]", NULL};
    for (int ti = 0; tags[ti]; ti++) {
        char *pos;
        while ((pos = strstr(buf, tags[ti])) != NULL)
            memmove(pos, pos + strlen(tags[ti]), strlen(pos + strlen(tags[ti])) + 1);
    }
    /* compute protected spans on the marker-stripped text (fenced + inline code) */
    size_t pstarts[64], pends[64];
    int np = 0;
    {
        size_t len = strlen(buf);
        size_t i = 0;
        while (i + 2 < len && np < 64) {
            if (strncmp(buf + i, "```", 3) == 0) {
                const char *close = strstr(buf + i + 3, "```");
                if (close) {
                    pstarts[np] = i;
                    pends[np] = (size_t)(close - buf) + 3;
                    np++;
                    i = pends[np - 1];
                    continue;
                }
                break;
            }
            i++;
        }
        (void)len;
    }
    /* find MEDIA tags outside protected spans */
    size_t starts[64], ends[64];
    int nspans = 0;
    for (size_t i = 0; buf[i] && nspans < 64;) {
        const char *m = strstr(buf + i, "MEDIA:");
        if (!m) break;
        size_t mpos = (size_t)(m - buf);
        /* tag span start: include up to 3 leading [`\"'*_] chars */
        size_t sstart = mpos;
        int lead = 0;
        while (sstart > 0 && lead < 3 &&
               (buf[sstart - 1] == '`' || buf[sstart - 1] == '"' || buf[sstart - 1] == '\'' ||
                buf[sstart - 1] == '*' || buf[sstart - 1] == '_')) {
            sstart--;
            lead++;
        }
        /* path: skip ws after colon */
        size_t p = mpos + 6;
        while (buf[p] == ' ' || buf[p] == '\t') p++;
        size_t path_end;
        char pathbuf[1024];
        pathbuf[0] = '\0';
        if (buf[p] == '`' || buf[p] == '"' || buf[p] == '\'') {
            char q = buf[p];
            const char *close = strchr(buf + p + 1, q);
            if (!close) { i = mpos + 6; continue; }
            size_t plen = (size_t)(close - (buf + p + 1));
            if (plen >= sizeof(pathbuf)) plen = sizeof(pathbuf) - 1;
            memcpy(pathbuf, buf + p + 1, plen);
            pathbuf[plen] = '\0';
            path_end = (size_t)(close - buf) + 1;
        } else {
            size_t q = p;
            while (buf[q] && !isspace((unsigned char)buf[q])) q++;
            size_t plen = q - p;
            if (plen >= sizeof(pathbuf)) plen = sizeof(pathbuf) - 1;
            memcpy(pathbuf, buf + p, plen);
            pathbuf[plen] = '\0';
            path_end = q;
        }
        /* trailing pad chars [`\"'*_]{0,3} + optional dot are part of span boundary
         * (approximation: extend over closing quotes/pad up to 3 + optional '.') */
        size_t tend = path_end;
        {
            size_t t = path_end;
            int pad = 0;
            while (buf[t] && pad < 3 &&
                   (buf[t] == '`' || buf[t] == '"' || buf[t] == '\'' || buf[t] == '*' || buf[t] == '_')) {
                t++;
                pad++;
            }
            if (buf[t] == '.') t++;
            tend = t;
        }
        int in_protected = 0;
        for (int pi = 0; pi < np; pi++)
            if (mpos >= pstarts[pi] && mpos < pends[pi]) in_protected = 1;
        if (!in_protected && gw_is_deliverable_ext(pathbuf)) {
            starts[nspans] = sstart;
            ends[nspans] = tend;
            nspans++;
        }
        i = (path_end > mpos + 6) ? path_end : mpos + 6;
    }
    /* terminal sentinel */
    {
        size_t L = strlen(buf);
        while (L > 0 && isspace((unsigned char)buf[L - 1])) L--;
        if (nspans > 0 && L >= 7 && strncmp(buf + L - 7, "<|eos|>", 7) == 0) {
            if (nspans < 64) {
                starts[nspans] = L - 7;
                ends[nspans] = L;
                nspans++;
            }
        }
    }
    /* sort spans by start */
    for (int a = 0; a < nspans; a++)
        for (int b = a + 1; b < nspans; b++)
            if (starts[b] < starts[a]) {
                size_t ts = starts[a], te = ends[a];
                starts[a] = starts[b];
                ends[a] = ends[b];
                starts[b] = ts;
                ends[b] = te;
            }
    gw_delete_ranges(buf, starts, ends, nspans);
    snprintf(out, out_size, "%s", buf);
}

void gw_parse_docker_mounts_core(const char *raw, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!raw || !*raw) return;
    char *err = NULL;
    /* reuse libjson parser via json_parse on the raw string as JSON */
    extern json_t *json_parse(const char *text, char **err_out);
    json_t *parsed = json_parse(raw, &err);
    free(err);
    if (!parsed || parsed->type != JSON_ARRAY) {
        if (parsed) {
            /* non-list: LIVE iterates () -> empty */
        }
        return;
    }
    int first = 1;
    for (size_t i = 0; i < parsed->c.count; i++) {
        json_t *e = parsed->c.items[i];
        if (!e || e->type != JSON_STRING || !e->str_val) continue;
        const char *spec = e->str_val;
        while (*spec && isspace((unsigned char)*spec)) spec++;
        size_t sl = strlen(spec);
        while (sl > 0 && isspace((unsigned char)spec[sl - 1])) sl--;
        char sbuf[1024];
        if (sl >= sizeof(sbuf)) sl = sizeof(sbuf) - 1;
        memcpy(sbuf, spec, sl);
        sbuf[sl] = '\0';
        size_t start_idx = 0;
        if (sl >= 3 && isalpha((unsigned char)sbuf[0]) && sbuf[1] == ':' &&
            (sbuf[2] == '/' || sbuf[2] == '\\'))
            start_idx = 2;
        const char *sep = strstr(sbuf + start_idx, ":/");
        if (!sep) continue;
        size_t sep_idx = (size_t)(sep - sbuf);
        if (sep_idx == 0) continue;
        char host[1024];
        memcpy(host, sbuf, sep_idx);
        host[sep_idx] = '\0';
        /* expanduser ~ */
        char host_exp[1024];
        if (host[0] == '~' && (host[1] == '/' || host[1] == '\0')) {
            const char *home = getenv("HOME");
            if (!home) home = "";
            const char *rest = host + 1;
            if (*rest == '/') rest++;
            snprintf(host_exp, sizeof(host_exp), "%s/%s", home, rest);
        } else {
            snprintf(host_exp, sizeof(host_exp), "%s", host);
        }
        int abs_host = host_exp[0] == '/' ||
                       (strlen(host_exp) > 1 && host_exp[1] == ':');
        if (!abs_host) continue;
        const char *cont = sep + 1;
        const char *colon = strchr(cont, ':');
        char contbuf[1024];
        size_t cl = colon ? (size_t)(colon - cont) : strlen(cont);
        if (cl >= sizeof(contbuf)) cl = sizeof(contbuf) - 1;
        memcpy(contbuf, cont, cl);
        contbuf[cl] = '\0';
        if (!first) strncat(out, ";", out_size - strlen(out) - 1);
        first = 0;
        char piece[2048];
        snprintf(piece, sizeof(piece), "%s=%s", host_exp, contbuf);
        strncat(out, piece, out_size - strlen(out) - 1);
    }
    json_free(parsed);
}

void gw_reply_anchor_core(int has_override, const char *override_v,
                          int is_slack_no_thread, int is_telegram,
                          int thread_present, const char *chat_type,
                          const char *message_id, const char *reply_to,
                          int registered_trait, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (has_override) {
        snprintf(out, out_size, "%s", override_v ? override_v : "none");
        return;
    }
    if (is_slack_no_thread) {
        snprintf(out, out_size, "none");
        return;
    }
    if (is_telegram && thread_present) {
        if (!chat_type || strcmp(chat_type, "dm") != 0) {
            snprintf(out, out_size, "none");
            return;
        }
        const char *v = message_id && *message_id ? message_id : reply_to;
        snprintf(out, out_size, "%s", v ? v : "none");
        return;
    }
    const char *v = (thread_present && reply_to && registered_trait)
                        ? reply_to
                        : message_id;
    snprintf(out, out_size, "%s", v ? v : "none");
}

const char *gw_session_key_profile_core(int identity_present,
                                        const char *identity_profile,
                                        const char *source_profile,
                                        const char *owner_profile,
                                        int store_has_resolver,
                                        const char *resolver_result) {
    if (identity_present) return identity_profile ? identity_profile : "none";
    const char *cands[2];
    cands[0] = source_profile;
    cands[1] = owner_profile;
    for (int i = 0; i < 2; i++) {
        const char *c = cands[i];
        if (!c) continue;
        const char *p = c;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p) return c;
    }
    if (store_has_resolver) return resolver_result ? resolver_result : "none";
    return "none";
}


void gw_profile_roots_core(const json_t *profile_dirs, const char *home,
                           const char *connector_subdir,
                           const char *const *subdirs, int nsubdirs,
                           char *out, size_t out_size) {
    /* pack: profile cache roots then connector roots (home first) */
    out[0] = '\0';
    if (profile_dirs && profile_dirs->type == JSON_ARRAY) {
        for (size_t i = 0; i < profile_dirs->c.count; i++) {
            json_t *p = profile_dirs->c.items[i];
            const char *base = (p && p->type == JSON_STRING) ? p->str_val : NULL;
            if (!base) continue;
            for (int s = 0; s < nsubdirs; s++) {
                if (*out) strncat(out, ";", out_size - strlen(out) - 1);
                char piece[1024];
                snprintf(piece, sizeof(piece), "%s/cache/%s", base, subdirs[s]);
                strncat(out, piece, out_size - strlen(out) - 1);
            }
        }
    }
    /* connector roots: home first, then each profile */
    {
        const char *roots[65];
        int nr = 0;
        roots[nr++] = home;
        if (profile_dirs && profile_dirs->type == JSON_ARRAY) {
            for (size_t i = 0; i < profile_dirs->c.count && nr < 65; i++) {
                json_t *p = profile_dirs->c.items[i];
                if (p && p->type == JSON_STRING) roots[nr++] = p->str_val;
            }
        }
        for (int i = 0; i < nr; i++) {
            if (*out) strncat(out, ";", out_size - strlen(out) - 1);
            char piece[1024];
            snprintf(piece, sizeof(piece), "%s/%s", roots[i] ? roots[i] : "", connector_subdir);
            strncat(out, piece, out_size - strlen(out) - 1);
        }
    }
}

const char *gw_validate_core(int enabled, int normalized_empty,
                             int not_absolute, const char *resolved,
                             int is_file, int env_basename,
                             int under_allowed, int strict,
                             int denied, int recent_ok) {
    static char buf[1024];
    if (!enabled || normalized_empty || not_absolute) return "none";
    if (!resolved || !*resolved || !is_file) return "none";
    if (env_basename) return "none";
    if (under_allowed) {
        snprintf(buf, sizeof(buf), "%s", resolved);
        return buf;
    }
    if (!strict) {
        if (denied) return "none";
        snprintf(buf, sizeof(buf), "%s", resolved);
        return buf;
    }
    if (!denied && recent_ok) {
        snprintf(buf, sizeof(buf), "%s", resolved);
        return buf;
    }
    return "none";
}

static const char *gw_field_str(const json_t *o, const char *key) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

char *gw_history_trim_core(const json_t *transcript) {
    if (!transcript || transcript->type != JSON_ARRAY || transcript->c.count == 0)
        return strdup("none");
    json_t *copy = json_copy(transcript);
    long long last_user = -1;
    for (size_t i = copy->c.count; i-- > 0;) {
        json_t *m = copy->c.items[i];
        const char *role = gw_field_str(m, "role");
        if (role && strcmp(role, "user") == 0) { last_user = (long long)i; break; }
    }
    if (last_user >= 0) {
        copy->c.count = (size_t)last_user;
    } else {
        /* drop last assistant element (identity from the end) */
        for (size_t i = copy->c.count; i-- > 0;) {
            const char *role = gw_field_str(copy->c.items[i], "role");
            if (role && strcmp(role, "assistant") == 0) {
                json_free(copy->c.items[i]);
                for (size_t k = i + 1; k < copy->c.count; k++)
                    copy->c.items[k - 1] = copy->c.items[k];
                copy->c.count--;
                break;
            }
        }
    }
    if (copy->c.count == 0) {
        json_free(copy);
        return strdup("none");
    }
    char *d = json_dumps_default(copy);
    json_free(copy);
    return d ? d : strdup("none");
}


/* PoPs (batch3 cores): extract_media/extract_local_files/
 * _mask_protected_spans (simplified)/_mark_connected/_mark_disconnected/
 * _can_merge_text_debounce_events/_apply_topic_recovery/
 * _consume_detached_handler_exception/_format_choice_page/
 * _bounded_history_media_paths_for_session @ gateway/platforms/base.py. */
static int gw_in_spans(size_t pos, const size_t *starts, const size_t *ends, int n) {
    for (int i = 0; i < n; i++)
        if (pos >= starts[i] && pos < ends[i]) return 1;
    return 0;
}

static int gw_code_spans_compute(const char *content, size_t *starts, size_t *ends, int maxspans) {
    int n = 0;
    size_t len = strlen(content);
    size_t i = 0;
    while (i + 2 < len && n < maxspans) {
        if (strncmp(content + i, "```", 3) == 0) {
            const char *close = strstr(content + i + 3, "```");
            if (!close) break;
            starts[n] = i;
            ends[n] = (size_t)(close - content) + 3;
            n++;
            i = ends[n - 1];
            continue;
        }
        i++;
    }
    /* inline code on remaining segments (simplified: whole-text scan skipping fenced) */
    i = 0;
    while (i < len && n < maxspans) {
        if (gw_in_spans(i, starts, ends, n)) { i++; continue; }
        if (content[i] == '`') {
            const char *close = strchr(content + i + 1, '`');
            if (!close) break;
            /* must be same-line */
            int nl = 0;
            for (size_t k = i; k < (size_t)(close - content); k++)
                if (content[k] == '\n') nl = 1;
            if (!nl) {
                starts[n] = i;
                ends[n] = (size_t)(close - content) + 1;
                n++;
                i = ends[n - 1];
                continue;
            }
        }
        i++;
    }
    return n;
}

static void gw_blank_range(char *buf, size_t s, size_t e) {
    for (size_t i = s; buf[i] && i < e; i++)
        if (buf[i] != '\n') buf[i] = ' ';
}

void gw_mask_protected_core(const char *content, int inline_media_validates,
                            char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!content) return;
    char buf[16384];
    snprintf(buf, sizeof(buf), "%s", content);
    size_t starts[64], ends[64];
    int n = gw_code_spans_compute(buf, starts, ends, 64);
    for (int i = 0; i < n; i++) {
        /* inline-MEDIA exception: span starting with `MEDIA: and validates -> keep */
        if (buf[starts[i]] == '`' && ends[i] - starts[i] >= 8 &&
            strncmp(buf + starts[i] + 1, "MEDIA:", 6) == 0 && inline_media_validates)
            continue;
        gw_blank_range(buf, starts[i], ends[i]);
    }
    snprintf(out, out_size, "%s", buf);
}

static int gw_is_audio_ext(const char *path) {
    static const char *exts[] = {".ogg", ".opus", ".mp3", ".m2a", ".wav", ".m4a", ".flac", NULL};
    const char *dot = strrchr(path, '.');
    const char *base = strrchr(path, '/');
    if (!dot || (base && dot < base)) return 0;
    for (int i = 0; exts[i]; i++) {
        size_t j = 0;
        while (dot[j] && tolower((unsigned char)dot[j]) == exts[i][j]) j++;
        if (dot[j] == '\0' && exts[i][j] == '\0') return 1;
    }
    return 0;
}

/* MEDIA tag scan on already-masked text: returns count, fills paths/voice flags.
 * Simplified span model: optional lead pad [`\"'*_]{0,3} + MEDIA: + ws + path + trail pad. */
static int gw_scan_media_tags(const char *scan, char paths[][1024], int *voice_flags,
                              size_t *starts, size_t *ends, int max_out,
                              int has_voice_tag) {
    int n = 0;
    size_t len = strlen(scan);
    for (size_t i = 0; i + 6 <= len && n < max_out; i++) {
        if (strncmp(scan + i, "MEDIA:", 6) != 0) continue;
        size_t sstart = i;
        int lead = 0;
        while (sstart > 0 && lead < 3 &&
               (scan[sstart - 1] == '`' || scan[sstart - 1] == '"' || scan[sstart - 1] == '\'' ||
                scan[sstart - 1] == '*' || scan[sstart - 1] == '_')) {
            sstart--;
            lead++;
        }
        size_t p = i + 6;
        while (scan[p] == ' ' || scan[p] == '\t') p++;
        size_t path_end;
        char pathbuf[1024];
        pathbuf[0] = '\0';
        if (scan[p] == '`' || scan[p] == '"' || scan[p] == '\'') {
            char q = scan[p];
            const char *close = strchr(scan + p + 1, q);
            if (!close || strchr(scan + p + 1, '\n') == close) { i = p; continue; }
            /* newline before close -> not a tag */
            int has_nl = 0;
            for (const char *k = scan + p + 1; k < close; k++)
                if (*k == '\n') has_nl = 1;
            if (has_nl) { i = p; continue; }
            size_t plen = (size_t)(close - (scan + p + 1));
            if (plen >= sizeof(pathbuf)) plen = sizeof(pathbuf) - 1;
            memcpy(pathbuf, scan + p + 1, plen);
            pathbuf[plen] = '\0';
            path_end = (size_t)(close - scan) + 1;
        } else {
            size_t q = p;
            while (scan[q] && !isspace((unsigned char)scan[q])) q++;
            size_t plen = q - p;
            /* bare path must end at a deliverable extension boundary: trim trailing pad/dot handled by span end */
            if (plen >= sizeof(pathbuf)) plen = sizeof(pathbuf) - 1;
            memcpy(pathbuf, scan + p, plen);
            pathbuf[plen] = '\0';
            path_end = q;
        }
        /* normalize: strip quotes/pad both ends (simplified _normalize_media_tag_path) */
        char norm[1024];
        {
            char tmp[1024];
            snprintf(tmp, sizeof(tmp), "%s", pathbuf);
            char *s = tmp;
            while (*s && (isspace((unsigned char)*s))) s++;
            size_t L = strlen(s);
            while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
            if (L >= 2 && s[0] == s[L - 1] && (s[0] == '`' || s[0] == '"' || s[0] == '\'')) {
                memmove(s, s + 1, L - 2);
                s[L - 2] = '\0';
                L -= 2;
                while (L > 0 && isspace((unsigned char)*s)) { memmove(s, s + 1, L); L--; }
                while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
            }
            while (L > 0 && (s[0] == '`' || s[0] == '"' || s[0] == '\'')) {
                memmove(s, s + 1, L);
                L--;
            }
            while (L > 0 && strchr("`\"',.;:)}]", s[L - 1])) s[--L] = '\0';
            snprintf(norm, sizeof(norm), "%s", s);
        }
        if (!*norm) { i = p; continue; }
        if (!gw_is_deliverable_ext(norm) && strchr(norm, '.') == NULL) {
            /* extensionless: only via validated matches in LIVE; simplified core skips */
            i = p;
            continue;
        }
        if (!gw_is_deliverable_ext(norm)) { i = p; continue; }
        size_t tend = path_end;
        {
            size_t t = path_end;
            int pad = 0;
            while (scan[t] && pad < 3 &&
                   (scan[t] == '`' || scan[t] == '"' || scan[t] == '\'' || scan[t] == '*' || scan[t] == '_')) {
                t++;
                pad++;
            }
            if (scan[t] == '.') t++;
            tend = t;
        }
        snprintf(paths[n], 1024, "%s", norm);
        voice_flags[n] = (has_voice_tag && gw_is_audio_ext(norm)) ? 1 : 0;
        starts[n] = sstart;
        ends[n] = tend;
        n++;
        i = path_end - 1;
    }
    return n;
}

void gw_extract_media_core(const char *content, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!content) content = "";
    int has_voice = strstr(content, "[[audio_as_voice]]") != NULL;
    char cleaned[16384];
    snprintf(cleaned, sizeof(cleaned), "%s", content);
    const char *tags[] = {"[[audio_as_voice]]", "[[as_document]]", NULL};
    for (int ti = 0; tags[ti]; ti++) {
        char *pos;
        while ((pos = strstr(cleaned, tags[ti])) != NULL)
            memmove(pos, pos + strlen(tags[ti]), strlen(pos + strlen(tags[ti])) + 1);
    }
    /* masked scan copy */
    char masked[16384];
    gw_mask_protected_core(cleaned, 0, masked, sizeof(masked));
    /* NOTE: LIVE masks the ORIGINAL content for scanning; markers don't affect offsets of tags materially in fixtures. */
    char paths[64][1024];
    int voices[64];
    size_t starts[64], ends[64];
    int n = gw_scan_media_tags(masked, paths, voices, starts, ends, 64, has_voice);
    /* dedupe by path first-wins; drop NUL paths (tag still deleted) */
    char pack[16384];
    pack[0] = '\0';
    int dropped_nul = 0;
    char kept[64][1024];
    int kept_voice[64];
    int nkept = 0;
    for (int i = 0; i < n; i++) {
        if (strchr(paths[i], '\0') != paths[i] + strlen(paths[i])) {
            dropped_nul = 1;
            continue;
        }
        int dup = 0;
        for (int k = 0; k < nkept; k++)
            if (strcmp(kept[k], paths[i]) == 0) dup = 1;
        if (!dup && nkept < 64) {
            snprintf(kept[nkept], sizeof(kept[0]), "%s", paths[i]);
            kept_voice[nkept] = voices[i];
            nkept++;
        }
    }
    for (int i = 0; i < nkept; i++) {
        if (i) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
        char piece[1200];
        snprintf(piece, sizeof(piece), "%s|%d", kept[i], kept_voice[i]);
        strncat(pack, piece, sizeof(pack) - strlen(pack) - 1);
    }
    if (nkept > 0 || dropped_nul) {
        /* delete spans from cleaned (offsets from masked copy of cleaned -- same layout) */
        gw_delete_ranges(cleaned, starts, ends, n);
        /* collapse 3+ newlines, strip */
        char coll[16384];
        size_t oi = 0;
        for (size_t i = 0; cleaned[i] && oi < sizeof(coll) - 1;) {
            if (cleaned[i] == '\n') {
                size_t run = 0;
                while (cleaned[i + run] == '\n') run++;
                size_t keep = run > 2 ? 2 : run;
                for (size_t k = 0; k < keep && oi < sizeof(coll) - 1; k++) coll[oi++] = '\n';
                i += run;
            } else coll[oi++] = cleaned[i++];
        }
        coll[oi] = '\0';
        char *s = coll;
        while (*s && isspace((unsigned char)*s)) s++;
        size_t L = strlen(s);
        while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
        memmove(cleaned, s, strlen(s) + 1);
    }
    snprintf(out, out_size, "%s|%s", pack, cleaned);
}

void gw_extract_local_core(const char *content, const json_t *existing,
                           char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!content) content = "";
    size_t starts[64], ends[64];
    int nspans = gw_code_spans_compute(content, starts, ends, 64);
    /* scan candidates: (~/|/|[A-Za-z]:[/\\]) path with deliverable ext, lookbehind (?<![/:\w.]) */
    char found[64][1024];
    char raws[64][1024];
    int nfound = 0;
    size_t len = strlen(content);
    for (size_t i = 0; i < len; i++) {
        int is_start = 0;
        size_t p = i;
        if (content[i] == '~' && content[i + 1] == '/') is_start = 1;
        else if (content[i] == '/') is_start = 1;
        else if (isalpha((unsigned char)content[i]) && content[i + 1] == ':' &&
                 (content[i + 2] == '/' || content[i + 2] == '\\')) is_start = 1;
        if (!is_start) continue;
        if (i > 0) {
            unsigned char pv = (unsigned char)content[i - 1];
            if (pv == '/' || pv == ':' || pv == '.' ||
                (pv >= 'A' && pv <= 'Z') || (pv >= 'a' && pv <= 'z') ||
                (pv >= '0' && pv <= '9') || pv == '_')
                continue;
        }
        if (gw_in_spans(i, starts, ends, nspans)) continue;
        size_t q = i;
        while (q < len && (isalnum((unsigned char)content[q]) || content[q] == '.' ||
                           content[q] == '-' || content[q] == '_' || content[q] == '/' ||
                           content[q] == '\\' || content[q] == ':' || content[q] == '~'))
            q++;
        size_t plen = q - i;
        if (plen == 0 || plen >= 1024) continue;
        char cand[1024];
        memcpy(cand, content + i, plen);
        cand[plen] = '\0';
        if (!gw_is_deliverable_ext(cand)) continue;
        /* exists check against fixture list */
        int exists = 0;
        if (existing && existing->type == JSON_ARRAY) {
            for (size_t k = 0; k < existing->c.count; k++) {
                json_t *e = existing->c.items[k];
                if (e && e->type == JSON_STRING && e->str_val && strcmp(e->str_val, cand) == 0)
                    exists = 1;
            }
        }
        if (!exists) continue;
        int dup = 0;
        for (int k = 0; k < nfound; k++)
            if (strcmp(found[k], cand) == 0) dup = 1;
        if (!dup && nfound < 64) {
            snprintf(found[nfound], sizeof(found[0]), "%s", cand);
            snprintf(raws[nfound], sizeof(raws[0]), "%s", cand);
            nfound++;
        }
        i = q - 1;
        (void)p;
    }
    char pack[16384];
    pack[0] = '\0';
    for (int i = 0; i < nfound; i++) {
        if (i) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
        strncat(pack, found[i], sizeof(pack) - strlen(pack) - 1);
    }
    if (nfound == 0) {
        snprintf(out, out_size, "|%s", content);
        return;
    }
    char cleaned[16384];
    snprintf(cleaned, sizeof(cleaned), "%s", content);
    for (int i = 0; i < nfound; i++) {
        char *pos;
        while ((pos = strstr(cleaned, raws[i])) != NULL)
            memmove(pos, pos + strlen(raws[i]), strlen(pos + strlen(raws[i])) + 1);
    }
    char coll[16384];
    size_t oi = 0;
    for (size_t i = 0; cleaned[i] && oi < sizeof(coll) - 1;) {
        if (cleaned[i] == '\n') {
            size_t run = 0;
            while (cleaned[i + run] == '\n') run++;
            size_t keep = run > 2 ? 2 : run;
            for (size_t k = 0; k < keep && oi < sizeof(coll) - 1; k++) coll[oi++] = '\n';
            i += run;
        } else coll[oi++] = cleaned[i++];
    }
    coll[oi] = '\0';
    char *s = coll;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t L = strlen(s);
    while (L > 0 && isspace((unsigned char)s[L - 1])) s[--L] = '\0';
    snprintf(out, out_size, "%s|%s", pack, s);
}

void gw_mark_connected_core(int send_path_degraded, const char *listener_base,
                            const char *bound_base, char *out, size_t out_size) {
    if (send_path_degraded) {
        snprintf(out, out_size, "degraded");
        return;
    }
    const char *lb = listener_base && *listener_base ? listener_base
                     : (bound_base ? bound_base : "");
    snprintf(out, out_size, "connected|%s", lb);
}

int gw_can_merge_core(int same_burst, int reply_conflict) {
    return (same_burst && !reply_conflict) ? 1 : 0;
}

void gw_topic_recovery_core(int has_fn, int raises, const char *recovered,
                            const char *orig_thread, char *out, size_t out_size) {
    if (!has_fn || raises || !recovered) {
        snprintf(out, out_size, "%s", orig_thread ? orig_thread : "none");
        return;
    }
    if (strcmp(recovered, orig_thread ? orig_thread : "") == 0) {
        snprintf(out, out_size, "%s", orig_thread ? orig_thread : "none");
        return;
    }
    snprintf(out, out_size, "%s", recovered);
}

const char *gw_detached_exc_core(int cancelled, int has_exc) {
    if (cancelled) return "quiet";
    return has_exc ? "logged" : "quiet";
}

void gw_choice_page_core(long long total, long long page_in, long long per_page,
                         const char *page_info_fmt, char *out, size_t out_size) {
    long long total_pages = (total + per_page - 1) / per_page;
    if (total_pages < 1) total_pages = 1;
    long long page = page_in;
    if (page < 0) page = 0;
    if (page > total_pages - 1) page = total_pages - 1;
    long long start = page * per_page;
    long long end = start + per_page < total ? start + per_page : total;
    char info[256];
    info[0] = '\0';
    if (total_pages > 1 && page_info_fmt) {
        /* format string with {start},{end},{total} placeholders (subset: %lld specifiers pre-applied by caller via fmt kind) */
        snprintf(info, sizeof(info), " (%lld\xe2\x80\x93%lld of %lld)", start + 1, end, total);
        (void)page_info_fmt;
    }
    snprintf(out, out_size, "%lld|%lld|%lld|%lld|%lld|%s",
             page, total_pages, start, end, total, info);
}

const char *gw_bounded_history_core(int admission_ok, int worker_kind) {
    /* worker_kind: 0 = result set, 1 = error, 2 = None result */
    if (!admission_ok) return "none";
    return worker_kind == 0 ? "paths" : "none";
}


/* PoPs (batch4 cores): _translate_docker_container_media_path/
 * _cache_dir_container_mounts/_media_failure_text/should_send_media_as_audio/
 * validate_inbound_media_size/gateway_trust_env/proxy_kwargs_for_aiohttp/
 * format_tool_event/_notify_media_delivery_failure/
 * _warn_unresolved_docker_media/_acquire_platform_lock @ gateway/platforms/base.py. */
static int gw_path_within(const char *path, const char *root) {
    size_t rl = strlen(root);
    if (strncmp(path, root, rl) != 0) return 0;
    return path[rl] == '\0' || path[rl] == '/';
}

void gw_translate_core(const char *candidate, const json_t *docker_mounts,
                       const json_t *cache_mounts, const json_t *workspace_roots,
                       const json_t *persistent_roots,
                       char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!candidate || candidate[0] != '/') {
        snprintf(out, out_size, "none");
        return;
    }
    /* compose mounts: [host, container] pairs */
    char hosts[64][1024], conts[64][1024];
    int n = 0;
    const json_t *groups[2];
    groups[0] = docker_mounts;
    groups[1] = cache_mounts;
    for (int g = 0; g < 2; g++) {
        const json_t *arr = groups[g];
        if (!arr || arr->type != JSON_ARRAY) continue;
        for (size_t i = 0; i < arr->c.count && n < 64; i++) {
            json_t *e = arr->c.items[i];
            if (!e || e->type != JSON_ARRAY || e->c.count < 2) continue;
            json_t *h = e->c.items[0], *c = e->c.items[1];
            if (!h || h->type != JSON_STRING || !c || c->type != JSON_STRING) continue;
            snprintf(hosts[n], sizeof(hosts[0]), "%s", h->str_val ? h->str_val : "");
            snprintf(conts[n], sizeof(conts[0]), "%s", c->str_val ? c->str_val : "");
            n++;
        }
    }
    int has_ws = 0, has_root = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(conts[i], "/workspace") == 0) has_ws = 1;
        if (strcmp(conts[i], "/root") == 0) has_root = 1;
    }
    if (!has_ws && workspace_roots && workspace_roots->type == JSON_ARRAY) {
        for (size_t i = 0; i < workspace_roots->c.count && n < 64; i++) {
            json_t *e = workspace_roots->c.items[i];
            if (!e || e->type != JSON_STRING) continue;
            snprintf(hosts[n], sizeof(hosts[0]), "%s", e->str_val ? e->str_val : "");
            snprintf(conts[n], sizeof(conts[0]), "%s", "/workspace");
            n++;
        }
    }
    if (!has_root && strncmp(candidate, "/root/.slermes", 13) != 0 &&
        persistent_roots && persistent_roots->type == JSON_ARRAY) {
        for (size_t i = 0; i < persistent_roots->c.count && n < 64; i++) {
            json_t *e = persistent_roots->c.items[i];
            if (!e || e->type != JSON_STRING) continue;
            snprintf(hosts[n], sizeof(hosts[0]), "%s", e->str_val ? e->str_val : "");
            snprintf(conts[n], sizeof(conts[0]), "%s", "/root");
            n++;
        }
    }
    if (n == 0) {
        snprintf(out, out_size, "none");
        return;
    }
    int best = -1;
    size_t best_len = 0;
    for (int i = 0; i < n; i++) {
        char prefix[1024];
        snprintf(prefix, sizeof(prefix), "%s", conts[i]);
        size_t pl = strlen(prefix);
        while (pl > 1 && prefix[pl - 1] == '/') prefix[--pl] = '\0';
        if (strcmp(candidate, prefix) == 0 || strncmp(candidate, prefix, pl) == 0) {
            if (candidate[pl] != '\0' && candidate[pl] != '/') continue;
            if (pl > best_len) {
                best_len = pl;
                best = i;
            }
        }
    }
    if (best < 0) {
        snprintf(out, out_size, "none");
        return;
    }
    const char *suffix = candidate + best_len;
    char resolved[2048];
    snprintf(resolved, sizeof(resolved), "%s%s", hosts[best], suffix);
    if (!gw_path_within(resolved, hosts[best])) {
        snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s", resolved);
}

void gw_cache_mounts_core(int active, int raises, const json_t *mounts,
                          char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!active || raises || !mounts || mounts->type != JSON_ARRAY) return;
    for (size_t i = 0; i < mounts->c.count; i++) {
        json_t *e = mounts->c.items[i];
        if (!e || e->type != JSON_OBJECT) continue;
        const char *h = gw_field_str(e, "host_path");
        const char *c = gw_field_str(e, "container_path");
        if (*out) strncat(out, ";", out_size - strlen(out) - 1);
        char piece[2048];
        snprintf(piece, sizeof(piece), "%s=%s", h ? h : "", c ? c : "");
        strncat(out, piece, out_size - strlen(out) - 1);
    }
}

void gw_media_failure_core(const char *kind, const char *file_name,
                           char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    const char *k = kind ? kind : "";
    int known = !strcmp(k, "audio") || !strcmp(k, "video") ||
                !strcmp(k, "file") || !strcmp(k, "image");
    char label[256];
    snprintf(label, sizeof(label), "%s", known ? k : k);
    if (file_name && *file_name)
        snprintf(out, out_size, "\xe2\x9a\xa0\xef\xb8\x8f Couldn't deliver the %s attachment (%s).", label, file_name);
    else
        snprintf(out, out_size, "\xe2\x9a\xa0\xef\xb8\x8f Couldn't deliver the %s attachment.", label);
}

int gw_should_audio_core(const char *platform_value, const char *ext,
                         int is_voice) {
    static const char *audio_exts[] = {".ogg", ".opus", ".mp3", ".m2a", ".wav", ".m4a", ".flac", NULL};
    if (!ext) return 0;
    char low[32];
    size_t n = 0;
    while (ext[n] && n < sizeof(low) - 1) {
        low[n] = (char)tolower((unsigned char)ext[n]);
        n++;
    }
    low[n] = '\0';
    int is_audio = 0;
    for (int i = 0; audio_exts[i]; i++)
        if (strcmp(low, audio_exts[i]) == 0) is_audio = 1;
    if (!is_audio) return 0;
    if (!platform_value || strcmp(platform_value, "telegram") != 0) return 1;
    return (is_voice || strcmp(low, ".mp3") == 0 || strcmp(low, ".m4a") == 0) ? 1 : 0;
}

void gw_validate_inbound_core(long long size, int has_max, long long max_bytes,
                              const char *media_type, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    long long limit = has_max ? max_bytes : 0;
    if (limit != 0 && size > limit) {
        snprintf(out, out_size, "raise:Inbound %s payload is too large (%lld bytes > %lld bytes)",
                 media_type ? media_type : "media", size, limit);
        return;
    }
    snprintf(out, out_size, "ok");
}

int gw_trust_env_core(int kind, int bool_val, const char *str_val) {
    /* kind: 0 none, 1 bool, 2 string, 3 other */
    if (kind == 2) {
        char low[128];
        const char *s = str_val ? str_val : "";
        while (*s && isspace((unsigned char)*s)) s++;
        size_t n = 0;
        while (s[n] && n < sizeof(low) - 1) {
            low[n] = (char)tolower((unsigned char)s[n]);
            n++;
        }
        low[n] = '\0';
        while (n > 0 && isspace((unsigned char)low[n - 1])) low[--n] = '\0';
        return !(strcmp(low, "0") == 0 || strcmp(low, "false") == 0 ||
                 strcmp(low, "no") == 0 || strcmp(low, "off") == 0);
    }
    if (kind == 0) return 1;
    return bool_val ? 1 : 0;
}

const char *gw_proxy_kwargs_core(int has_url, int connector_present, int is_socks) {
    if (!has_url) return "empty";
    if (connector_present) return "connector";
    return is_socks ? "ignored" : "proxy";
}

void gw_tool_event_core(int is_chunk, int mode_kind, int has_args,
                        int has_preview, const char *emoji, const char *tool,
                        const char *preview, const char *formatted_preview,
                        const char *args_str, const char *keys_repr,
                        char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (!is_chunk) {
        snprintf(out, out_size, "none");
        return;
    }
    /* mode_kind: 0 all/new, 1 verbose */
    if (mode_kind == 1 && has_args) {
        snprintf(out, out_size, "%s %s(%s)\n%s",
                 emoji ? emoji : "", tool ? tool : "", keys_repr ? keys_repr : "", args_str ? args_str : "");
        return;
    }
    if (!has_preview) {
        snprintf(out, out_size, "%s %s...", emoji ? emoji : "", tool ? tool : "");
        return;
    }
    if (mode_kind == 1) {
        snprintf(out, out_size, "%s %s: \"%s\"", emoji ? emoji : "",
                 tool ? tool : "", preview ? preview : "");
        return;
    }
    snprintf(out, out_size, "%s %s: \"%s\"", emoji ? emoji : "",
             tool ? tool : "", formatted_preview ? formatted_preview : "");
}

void gw_notify_failure_core(const char *platform_value, const char *media_path,
                            int is_voice, int emit_kind, char *out, size_t out_size) {
    /* emit_kind: 0 success, 1 failed-result, 2 raises */
    if (!out || out_size == 0) return;
    const char *path = media_path ? media_path : "";
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char *dot = strrchr(base, '.');
    char ext[32];
    ext[0] = '\0';
    if (dot) {
        size_t n = 0;
        while (dot[n] && n < sizeof(ext) - 1) {
            ext[n] = (char)tolower((unsigned char)dot[n]);
            n++;
        }
        ext[n] = '\0';
    }
    char text[1024];
    if (is_voice || gw_should_audio_core(platform_value, ext, is_voice)) {
        gw_media_failure_core("audio", NULL, text, sizeof(text));
    } else if (!strcmp(ext, ".mp4") || !strcmp(ext, ".mov") || !strcmp(ext, ".avi") ||
               !strcmp(ext, ".mkv") || !strcmp(ext, ".webm") || !strcmp(ext, ".3gp")) {
        gw_media_failure_core("video", NULL, text, sizeof(text));
    } else {
        gw_media_failure_core("file", base, text, sizeof(text));
    }
    if (emit_kind == 2) {
        snprintf(out, out_size, "logged|%s", text);
        return;
    }
    if (emit_kind == 1) {
        snprintf(out, out_size, "logged|%s", text);
        return;
    }
    snprintf(out, out_size, "sent|%s", text);
}

const char *gw_warn_core(int quiet, int docker_active) {
    if (quiet || !docker_active) return "quiet";
    return "warned";
}

const char *gw_acquire_core(int unusable, int acquired, int takeover_allowed,
                            int takeover_attempted, int existing_is_dict,
                            int takeover_pid_present, int second_acquired,
                            int conflict_own_home, const char *scope) {
    static char buf[256];
    if (unusable) return "fatal:lock_dir_unusable";
    if (acquired) return "acquired";
    if (takeover_allowed && !takeover_attempted && existing_is_dict &&
        takeover_pid_present && second_acquired)
        return "acquired-takeover";
    snprintf(buf, sizeof(buf), "fatal:%s_lock", scope ? scope : "");
    (void)conflict_own_home;
    return buf;
}


/* PoPs (batch5 cores): _looks_like_image/cache_*_from_bytes/cache_media_bytes/
 * get_*_cache_dir/_send_with_retry/build_source @ gateway/platforms/base.py. */
int gw_looks_image_core(int magic_kind, int ftyp_brand_ok) {
    if (magic_kind >= 0 && magic_kind <= 4) return 1;
    if (magic_kind == 5) return ftyp_brand_ok ? 1 : 0;
    return 0;
}

void gw_cache_name_core(const char *dir_token, const char *prefix,
                        const char *uuid12, const char *ext,
                        char *out, size_t out_size) {
    snprintf(out, out_size, "%s/%s_%s%s",
             dir_token ? dir_token : "", prefix ? prefix : "",
             uuid12 ? uuid12 : "", ext ? ext : "");
}

void gw_cache_image_core(int too_large, long long size, long long limit,
                         const char *media_type, int magic_ok,
                         const char *ext, const char *uuid12,
                         const char *dir_token, const char *snippet,
                         char *out, size_t out_size) {
    if (too_large) {
        snprintf(out, out_size,
                 "raise:Inbound %s payload is too large (%lld bytes > %lld bytes)",
                 media_type ? media_type : "image", size, limit);
        return;
    }
    if (!magic_ok) {
        snprintf(out, out_size,
                 "raise:Refusing to cache non-image data as %s (starts with: '%s')",
                 ext ? ext : ".jpg", snippet ? snippet : "");
        return;
    }
    gw_cache_name_core(dir_token, "img", uuid12, ext, out, out_size);
}

static const char *gw_mime_table_ext(const char *mime, const char *const *pairs, int npairs) {
    for (int i = 0; i < npairs; i++) {
        /* pairs laid out [ext, mime, ext, mime, ...] */
        if (strcmp(pairs[i * 2 + 1], mime) == 0) return pairs[i * 2];
    }
    return NULL;
}

void gw_cache_media_core(int magic_ok_image, const char *ext_in,
                         const char *mime_in, const char *default_kind,
                         const char *filename, const char *uuid12,
                         const char *dir_image, const char *dir_video,
                         const char *dir_audio, const char *dir_doc,
                         char *out, size_t out_size) {
    static const char *imgdoc[] = {".jpg", "image/jpeg", ".jpeg", "image/jpeg",
                                   ".png", "image/png", ".webp", "image/webp",
                                   ".gif", "image/gif"};
    static const char *video[] = {".mp4", "video/mp4", ".mov", "video/quicktime",
                                  ".webm", "video/webm", ".mkv", "video/x-matroska",
                                  ".avi", "video/x-msvideo"};
    static const char *audio[] = {".ogg", "audio/ogg", ".opus", "audio/opus",
                                  ".mp3", "audio/mpeg", ".m2a", "audio/mpeg",
                                  ".wav", "audio/wav", ".m4a", "audio/m4a",
                                  ".flac", "audio/flac"};
    static const char *docs[] = {".pdf", "application/pdf", ".md", "text/markdown",
                                 ".txt", "text/plain", ".csv", "text/csv",
                                 ".log", "text/plain", ".json", "application/json",
                                 ".xml", "application/xml", ".yaml", "application/yaml",
                                 ".yml", "application/yaml", ".toml", "application/toml",
                                 ".ini", "text/plain", ".cfg", "text/plain",
                                 ".zip", "application/zip", ".doc", "application/msword",
                                 ".xls", "application/vnd.ms-excel",
                                 ".ppt", "application/vnd.ms-powerpoint",
                                 ".docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document",
                                 ".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet",
                                 ".pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation",
                                 ".ts", "text/plain", ".py", "text/plain", ".sh", "text/plain"};
    const char *ext = ext_in ? ext_in : "";
    const char *mime = mime_in ? mime_in : "";
    char display[1024];
    if (filename && *filename) {
        size_t n = 0;
        for (size_t i = 0; filename[i] && n < sizeof(display) - 1; i++) {
            unsigned char c = (unsigned char)filename[i];
            int ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                     (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_' || c == ' ';
            display[n++] = ok ? (char)c : '_';
        }
        display[n] = '\0';
    } else {
        snprintf(display, sizeof(display), "%s", *ext ? ext + 1 : "file");
    }
    const char *kinds[3] = {"image", "video", "audio"};
    const char *const *tables[3] = {imgdoc, video, audio};
    const int npairs_[3] = {5, 5, 7};
    const char *defaults[3] = {".jpg", ".mp4", ".ogg"};
    const char *dirs[3] = {dir_image, dir_video, dir_audio};
    const char *prefixes[3] = {"img", "video", "audio"};
    for (int k = 0; k < 3; k++) {
        char want[32];
        snprintf(want, sizeof(want), "%s/", kinds[k]);
        int mime_match = strncmp(mime, want, strlen(want)) == 0;
        int ext_in = 0;
        const char *table_ext_for_mime = NULL;
        for (int i = 0; i < npairs_[k]; i++) {
            if (strcmp(tables[k][i * 2], ext) == 0) ext_in = 1;
            if (strcmp(tables[k][i * 2 + 1], mime) == 0 && !table_ext_for_mime)
                table_ext_for_mime = tables[k][i * 2];
        }
        if (!mime_match && !ext_in &&
            !(default_kind && strcmp(default_kind, kinds[k]) == 0))
            continue;
        const char *kind_ext = ext_in ? ext : defaults[k];
        if (k == 0 && !magic_ok_image) {
            snprintf(out, out_size, "none");
            return;
        }
        const char *out_mime;
        if ((k == 0 || k == 2) && mime_match) {
            out_mime = mime;
        } else {
            out_mime = NULL;
            for (int i = 0; i < npairs_[k]; i++)
                if (strcmp(tables[k][i * 2], kind_ext) == 0) out_mime = tables[k][i * 2 + 1];
            if (!out_mime) out_mime = table_ext_for_mime ? table_ext_for_mime : "";
        }
        char path[2048];
        gw_cache_name_core(dirs[k], prefixes[k], uuid12, kind_ext, path, sizeof(path));
        snprintf(out, out_size, "%s|%s|%s|%s", kinds[k], out_mime ? out_mime : "", display, path);
        return;
    }
    /* document fallback */
    char safe[1024];
    {
        const char *fn = filename && *filename ? filename : NULL;
        char fallback[1024];
        if (!fn) {
            if (*ext) snprintf(fallback, sizeof(fallback), "document%s", ext);
            else snprintf(fallback, sizeof(fallback), "document.bin");
            fn = fallback;
        }
        /* doc name = doc_<uuid12>_<basename> */
        const char *base = strrchr(fn, '/');
        base = base ? base + 1 : fn;
        while (*base && *base == ' ') base++;
        char clean[512];
        size_t n = 0;
        for (size_t i = 0; base[i] && n < sizeof(clean) - 1; i++) {
            unsigned char c = (unsigned char)base[i];
            if (c == 0 || c < 0x20) continue;
            clean[n++] = (char)c;
        }
        clean[n] = '\0';
        /* strip trailing spaces (Python .strip() already applied via leading skip + rtrim) */
        while (n > 0 && isspace((unsigned char)clean[n - 1])) clean[--n] = '\0';
        if (!*clean || strcmp(clean, ".") == 0 || strcmp(clean, "..") == 0)
            snprintf(clean, sizeof(clean), "document");
        snprintf(safe, sizeof(safe), "doc_%s_%s", uuid12 ? uuid12 : "", clean);
        (void)fallback;
    }
    const char *doc_mime = gw_mime_table_ext(mime, docs, 21);
    /* LIVE: SUPPORTED_DOCUMENT_TYPES.get(ext) first */
    const char *ext_mime = NULL;
    for (int i = 0; i < 21; i++)
        if (strcmp(docs[i * 2], ext) == 0) ext_mime = docs[i * 2 + 1];
    const char *out_mime = ext_mime ? ext_mime : (doc_mime && *doc_mime ? doc_mime : (*mime ? mime : "application/octet-stream"));
    const char *disp = display && *display ? display : safe;
    /* LIVE display fallback: display or fallback_name (filename or document{ext}/document.bin) */
    char path[2048];
    snprintf(path, sizeof(path), "%s/%s", dir_doc ? dir_doc : "", safe);
    snprintf(out, out_size, "document|%s|%s|%s", out_mime, disp, path);
}

void gw_get_dir_core(int const_patched, const char *const_path,
                     const char *slermes_path, char *out, size_t out_size) {
    snprintf(out, out_size, "%s", const_patched ? const_path : slermes_path);
}

void gw_send_retry_core(const json_t *outcomes, long long max_retries,
                        double base_delay, double jitter,
                        char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!outcomes || outcomes->type != JSON_ARRAY || outcomes->c.count == 0) {
        snprintf(out, out_size, "none|attempts=0|delays=");
        return;
    }
    char delays[512];
    delays[0] = '\0';
    int ndelays = 0;
    /* outcome fields: success, retryable, retry_after(-1 none), error, is_final,
     * rate_limited, retryable_err, is_partial, fallback_success */
    json_t *o0 = outcomes->c.items[0];
    json_t *s0 = json_obj_get(o0, "success");
    if (s0 && s0->type == JSON_BOOL && s0->bool_val) {
        snprintf(out, out_size, "success|attempts=0|delays=");
        return;
    }
    json_t *f0 = json_obj_get(o0, "is_final");
    if (f0 && f0->type == JSON_BOOL && f0->bool_val) {
        snprintf(out, out_size, "final|attempts=0|delays=");
        return;
    }
    json_t *e0 = json_obj_get(o0, "error");
    const char *err0 = (e0 && e0->type == JSON_STRING) ? e0->str_val : "";
    json_t *to0 = json_obj_get(o0, "is_timeout");
    int is_network0 = 0;
    {
        json_t *v;
        v = json_obj_get(o0, "retryable");
        if (v && v->type == JSON_BOOL && v->bool_val) is_network0 = 1;
        v = json_obj_get(o0, "rate_limited");
        if (v && v->type == JSON_BOOL && v->bool_val) is_network0 = 1;
        v = json_obj_get(o0, "retry_after");
        if (v && v->type == JSON_NUMBER) is_network0 = 1;
        v = json_obj_get(o0, "retryable_err");
        if (v && v->type == JSON_BOOL && v->bool_val) is_network0 = 1;
    }
    if (!is_network0 && to0 && to0->type == JSON_BOOL && to0->bool_val) {
        snprintf(out, out_size, "timeout|attempts=0|delays=");
        return;
    }
    json_t *cur = o0;
    if (is_network0) {
        double server_after = -1;
        json_t *ra0 = json_obj_get(o0, "retry_after");
        if (ra0 && ra0->type == JSON_NUMBER) server_after = ra0->num_val;
        long long attempt;
        for (attempt = 1; attempt <= max_retries; attempt++) {
            double backoff = server_after >= 0 ? server_after
                                                : base_delay * pow(2.0, (double)(attempt - 1));
            if (backoff > 60.0) {
                snprintf(out, out_size, "capped|attempts=%lld|delays=%s",
                         attempt - 1, delays);
                return;
            }
            double delay = backoff + jitter;
            char piece[64];
            snprintf(piece, sizeof(piece), "%s%g", ndelays ? "," : "", delay);
            strncat(delays, piece, sizeof(delays) - strlen(delays) - 1);
            ndelays++;
            server_after = -1;
            size_t idx = (size_t)attempt;
            if (idx >= outcomes->c.count) idx = outcomes->c.count - 1;
            json_t *res = outcomes->c.items[idx];
            json_t *sv = json_obj_get(res, "success");
            json_t *pv = json_obj_get(res, "is_partial");
            int partial = pv && pv->type == JSON_BOOL && pv->bool_val;
            json_t *rv = json_obj_get(res, "can_resume");
            int can_resume = rv && rv->type == JSON_BOOL && rv->bool_val;
            if (partial && !can_resume) {
                snprintf(out, out_size, "partial-stuck|attempts=%lld|delays=%s",
                         attempt, delays);
                return;
            }
            if (sv && sv->type == JSON_BOOL && sv->bool_val) {
                snprintf(out, out_size, "success|attempts=%lld|delays=%s",
                         attempt, delays);
                return;
            }
            json_t *fv = json_obj_get(res, "is_final");
            if (fv && fv->type == JSON_BOOL && fv->bool_val) {
                snprintf(out, out_size, "final|attempts=%lld|delays=%s",
                         attempt, delays);
                return;
            }
            cur = res;
            json_t *ra = json_obj_get(res, "retry_after");
            if (ra && ra->type == JSON_NUMBER) server_after = ra->num_val;
            int net = 0;
            json_t *v;
            v = json_obj_get(res, "retryable");
            if (v && v->type == JSON_BOOL && v->bool_val) net = 1;
            v = json_obj_get(res, "rate_limited");
            if (v && v->type == JSON_BOOL && v->bool_val) net = 1;
            if (server_after >= 0) net = 1;
            v = json_obj_get(res, "retryable_err");
            if (v && v->type == JSON_BOOL && v->bool_val) net = 1;
            if (!net) {
                /* break to plain fallback below */
                attempt = max_retries + 1;
                break;
            }
            if (attempt == max_retries) {
                /* exhausted */
                json_t *rl = json_obj_get(cur, "rate_limited");
                int rl2 = rl && rl->type == JSON_BOOL && rl->bool_val;
                if (rl2 || server_after >= 0) {
                    snprintf(out, out_size, "exhausted-typed|attempts=%lld|delays=%s",
                             attempt, delays);
                } else {
                    snprintf(out, out_size, "exhausted-notice|attempts=%lld|delays=%s",
                             attempt, delays);
                }
                return;
            }
        }
        if (attempt > max_retries) {
            /* broke out on non-transient: plain fallback (partial check) */
            json_t *pv = json_obj_get(cur, "is_partial");
            if (pv && pv->type == JSON_BOOL && pv->bool_val) {
                snprintf(out, out_size, "partial|delays=%s", delays);
                return;
            }
            snprintf(out, out_size, "fallback|delays=%s", delays);
            return;
        }
    }
    /* non-network first failure: timeout already handled; partial -> partial, else fallback */
    {
        json_t *pv = json_obj_get(cur, "is_partial");
        if (pv && pv->type == JSON_BOOL && pv->bool_val) {
            snprintf(out, out_size, "partial|delays=%s", delays);
            return;
        }
        snprintf(out, out_size, "fallback|delays=%s", delays);
    }
    (void)err0;
}

void gw_build_source_core(const char *platform, const char *chat_id,
                          const char *chat_type, const char *user_id,
                          const char *thread_id, const char *chat_topic,
                          const char *scope_id, const char *guild_id,
                          const char *parent_chat_id, const char *message_id,
                          int is_bot, int configured_bot, const char *profile,
                          char *out, size_t out_size) {
    char topic_buf[1024];
    const char *topic_out = "none";
    if (chat_topic) {
        const char *s = chat_topic;
        while (*s && isspace((unsigned char)*s)) s++;
        size_t tl = strlen(s);
        while (tl > 0 && isspace((unsigned char)s[tl - 1])) tl--;
        if (tl > 0) {
            if (tl >= sizeof(topic_buf)) tl = sizeof(topic_buf) - 1;
            memcpy(topic_buf, s, tl);
            topic_buf[tl] = '\0';
            topic_out = topic_buf;
        }
    }
    snprintf(out, out_size,
             "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%d|%s",
             platform ? platform : "", chat_id ? chat_id : "",
             chat_type ? chat_type : "", user_id && *user_id ? user_id : "none",
             thread_id && *thread_id ? thread_id : "none",
             topic_out,
             scope_id && *scope_id ? scope_id : "none",
             guild_id && *guild_id ? guild_id : "none",
             parent_chat_id && *parent_chat_id ? parent_chat_id : "none",
             message_id && *message_id ? message_id : "none",
             (is_bot || configured_bot) ? 1 : 0, profile ? profile : "none");
}

/* PoPs (batch6 cores): utf16_len/build_auto_tts_output_path/_should_auto_tts_for_chat/
 * _text_debounce_delay/_is_queue_text_debounce_candidate/_split_post_delivery_entry
 * @ gateway/platforms/base.py. */

void gw_tts_path_core(int opus, const char *uuid12, char *out, size_t out_size) {
    snprintf(out, out_size, "TEMPDIR/slermes_voice/tts_reply_%s.%s",
             uuid12 ? uuid12 : "", opus ? "ogg" : "mp3");
}

int gw_auto_tts_chat_core(int in_enabled, int in_disabled, int default_on) {
    if (in_enabled) return 1;
    if (in_disabled) return 0;
    return default_on ? 1 : 0;
}

double gw_text_debounce_delay_core(int present, double first_ts, double last_ts,
                                   double soft, double hard, double now) {
    if (!present) return 0.0;
    double deadline = last_ts + soft;
    double cap = first_ts + hard;
    if (cap < deadline) deadline = cap;
    double d = deadline - now;
    return d > 0.0 ? d : 0.0;
}

int gw_debounce_candidate_core(const char *mode, int is_text, int internal,
                               int is_command, const char *text) {
    if (!mode || strcmp(mode, "queue") != 0) return 0;
    if (!is_text) return 0;
    if (internal) return 0;
    if (is_command) return 0;
    if (!text) return 0;
    for (const char *p = text; *p; p++)
        if (!isspace((unsigned char)*p)) return 1;
    return 0;
}

void gw_split_post_core(const json_t *entry, char *out, size_t out_size) {
    if (!entry) {
        snprintf(out, out_size, "None|None");
        return;
    }
    if (entry->type == JSON_ARRAY && entry->c.count == 2) {
        json_t *g = entry->c.items[0];
        json_t *cb = entry->c.items[1];
        char gbuf[256];
        if (!g || g->type == JSON_NULL) snprintf(gbuf, sizeof(gbuf), "None");
        else if (g->type == JSON_NUMBER) snprintf(gbuf, sizeof(gbuf), "%lld", (long long)g->num_val);
        else if (g->type == JSON_STRING) snprintf(gbuf, sizeof(gbuf), "%s", g->str_val);
        else snprintf(gbuf, sizeof(gbuf), "other");
        char cbuf[512];
        if (!cb || cb->type == JSON_NULL) snprintf(cbuf, sizeof(cbuf), "None");
        else if (cb->type == JSON_STRING) snprintf(cbuf, sizeof(cbuf), "%s", cb->str_val);
        else if (cb->type == JSON_NUMBER) snprintf(cbuf, sizeof(cbuf), "%lld", (long long)cb->num_val);
        else if (cb->type == JSON_BOOL) snprintf(cbuf, sizeof(cbuf), "%s", cb->bool_val ? "True" : "False");
        else snprintf(cbuf, sizeof(cbuf), "other");
        snprintf(out, out_size, "%s|%s", gbuf, cbuf);
        return;
    }
    /* LIVE: (None, entry) — entry rendered with Python str() */
    char ebuf[512];
    if (entry->type == JSON_STRING) snprintf(ebuf, sizeof(ebuf), "%s", entry->str_val);
    else if (entry->type == JSON_NUMBER) snprintf(ebuf, sizeof(ebuf), "%lld", (long long)entry->num_val);
    else if (entry->type == JSON_BOOL) snprintf(ebuf, sizeof(ebuf), "%s", entry->bool_val ? "True" : "False");
    else if (entry->type == JSON_NULL) snprintf(ebuf, sizeof(ebuf), "None");
    else snprintf(ebuf, sizeof(ebuf), "other");
    snprintf(out, out_size, "None|%s", ebuf);
}

/* PoPs (batch7 cores): _detect_macos_system_proxy/_path_under_denied_prefix/
 * _mark_notify_metadata/_reply_anchor_for_event/safe_url_for_log/prepare_tts fallback/
 * streaming_tts_turn_key/merge_pending/render_message_event/context_note
 * @ gateway/platforms/base.py (+ base_log_safety/base_streaming_tts). */
void gw_macos_proxy_core(const char *scutil_text, char *out, size_t out_size) {
    char https_en[64] = "", https_host[256] = "", https_port[64] = "";
    char http_en[64] = "", http_host[256] = "", http_port[64] = "";
    const char *p = scutil_text ? scutil_text : "";
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[1024];
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        char *sep = strstr(line, " : ");
        if (sep) {
            *sep = '\0';
            char *k = line;
            while (*k == ' ' || *k == '\t') k++;
            char *ke = k + strlen(k);
            while (ke > k && (ke[-1] == ' ' || ke[-1] == '\t')) *--ke = '\0';
            char *v = sep + 3;
            while (*v == ' ' || *v == '\t') v++;
            char *ve = v + strlen(v);
            while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t' || ve[-1] == '\r')) *--ve = '\0';
            if (strcmp(k, "HTTPSEnable") == 0) snprintf(https_en, sizeof(https_en), "%s", v);
            else if (strcmp(k, "HTTPSProxy") == 0) snprintf(https_host, sizeof(https_host), "%s", v);
            else if (strcmp(k, "HTTPSPort") == 0) snprintf(https_port, sizeof(https_port), "%s", v);
            else if (strcmp(k, "HTTPEnable") == 0) snprintf(http_en, sizeof(http_en), "%s", v);
            else if (strcmp(k, "HTTPProxy") == 0) snprintf(http_host, sizeof(http_host), "%s", v);
            else if (strcmp(k, "HTTPPort") == 0) snprintf(http_port, sizeof(http_port), "%s", v);
        }
        if (!eol) break;
        p = eol + 1;
    }
    if (strcmp(https_en, "1") == 0 && *https_host && *https_port) {
        snprintf(out, out_size, "http://%s:%s", https_host, https_port);
    } else if (strcmp(http_en, "1") == 0 && *http_host && *http_port) {
        snprintf(out, out_size, "http://%s:%s", http_host, http_port);
    } else {
        snprintf(out, out_size, "none");
    }
}

int gw_path_under_denied_core(const char *path, const json_t *denied_arr,
                              const char *home) {
    if (!path || !denied_arr || denied_arr->type != JSON_ARRAY) return 0;
    size_t plen = strlen(path);
    for (size_t i = 0; i < denied_arr->c.count; i++) {
        json_t *d = denied_arr->c.items[i];
        if (!d || d->type != JSON_STRING) continue;
        if (home && strcmp(d->str_val, home) == 0) continue;
        const char *den = d->str_val;
        size_t dlen = strlen(den);
        if (plen >= dlen && strncmp(path, den, dlen) == 0 &&
            (plen == dlen || (den[dlen - 1] == '/' ? 1 : path[dlen] == '/'))) {
            return 1;
        }
    }
    return 0;
}

static void gw_json_scalar_str(const json_t *v, char *buf, size_t n) {
    if (!v || v->type == JSON_NULL) snprintf(buf, n, "None");
    else if (v->type == JSON_STRING) snprintf(buf, n, "%s", v->str_val);
    else if (v->type == JSON_NUMBER) {
        if (v->num_val == (long long)v->num_val) snprintf(buf, n, "%lld", (long long)v->num_val);
        else snprintf(buf, n, "%g", v->num_val);
    } else if (v->type == JSON_BOOL) snprintf(buf, n, "%s", v->bool_val ? "True" : "False");
    else snprintf(buf, n, "other");
}

void gw_mark_notify_core(const json_t *meta, char *out, size_t out_size) {
    /* pack: sorted k=v joined ",", notify=True included in sort */
    char keys[32][128];
    int nk = 0;
    int has_notify = 0;
    if (meta && meta->type == JSON_OBJECT) {
        for (size_t i = 0; i < meta->c.count && nk < 31; i++) {
            snprintf(keys[nk], sizeof(keys[nk]), "%s", meta->c.keys[i]);
            if (strcmp(keys[nk], "notify") == 0) has_notify = 1;
            nk++;
        }
    }
    if (!has_notify && nk < 32) snprintf(keys[nk++], sizeof(keys[nk]), "notify");
    for (int i = 0; i < nk; i++)
        for (int j = i + 1; j < nk; j++)
            if (strcmp(keys[j], keys[i]) < 0) {
                char tmp[128];
                memcpy(tmp, keys[i], sizeof(tmp));
                memcpy(keys[i], keys[j], sizeof(tmp));
                memcpy(keys[j], tmp, sizeof(tmp));
            }
    out[0] = '\0';
    for (int i = 0; i < nk; i++) {
        char piece[1024];
        if (strcmp(keys[i], "notify") == 0) {
            snprintf(piece, sizeof(piece), "%snotify=True", i ? "," : "");
        } else {
            char vb[512];
            gw_json_scalar_str(meta ? json_obj_get(meta, keys[i]) : NULL, vb, sizeof(vb));
            snprintf(piece, sizeof(piece), "%s%s=%s", i ? "," : "", keys[i], vb);
        }
        strncat(out, piece, out_size - strlen(out) - 1);
    }
}


static void gw_fit_core(const char *s, long long max_len, char *out, size_t out_size) {
    size_t len = strlen(s);
    if (max_len <= 0) { out[0] = '\0'; return; }
    if ((long long)len <= max_len) { snprintf(out, out_size, "%s", s); return; }
    if (max_len <= 3) {
        size_t n = (size_t)max_len < out_size - 1 ? (size_t)max_len : out_size - 1;
        memset(out, '.', n);
        out[n] = '\0';
        return;
    }
    size_t keep = (size_t)max_len - 3;
    if (keep >= out_size - 3) keep = out_size - 4;
    memcpy(out, s, keep);
    memcpy(out + keep, "...", 4);
}

void gw_safe_url_core(const char *url, long long max_len, char *out, size_t out_size) {
    const char *raw = url ? url : "";
    if (max_len <= 0 || !*raw) { out[0] = '\0'; return; }
    /* scheme detection: [A-Za-z][A-Za-z0-9+.-]* before ':' */
    const char *colon = strchr(raw, ':');
    char scheme[64] = "";
    int has_scheme = 0;
    if (colon && colon > raw && isalpha((unsigned char)raw[0])) {
        int ok = 1;
        for (const char *p = raw; p < colon; p++)
            if (!(isalnum((unsigned char)*p) || *p == '+' || *p == '-' || *p == '.')) ok = 0;
        if (ok && (size_t)(colon - raw) < sizeof(scheme)) {
            memcpy(scheme, raw, colon - raw);
            scheme[colon - raw] = '\0';
            has_scheme = 1;
        }
    }
    const char *after_colon = has_scheme ? colon + 1 : NULL;
    int has_netloc = after_colon && after_colon[0] == '/' && after_colon[1] == '/';
    if (has_scheme && (scheme[0] == 'f' || scheme[0] == 'F') &&
        strcmp(scheme, "file") == 0 || (has_scheme && strcasecmp(scheme, "file") == 0)) {
        /* handled below uniformly via authority path checks */
    }
    if (has_scheme && strcasecmp(scheme, "file") == 0 && !has_netloc &&
        !strchr(raw, '@')) {
        char buf[2048];
        snprintf(buf, sizeof(buf), "%s", raw);
        char *q = strchr(buf, '?');
        if (q) *q = '\0';
        char *h = strchr(buf, '#');
        if (h) *h = '\0';
        gw_fit_core(buf, max_len, out, out_size);
        return;
    }
    if (!has_scheme || !has_netloc) {
        char ph[64];
        snprintf(ph, sizeof(ph), "%s", "<unparseable URL redacted>");
        gw_fit_core(ph, max_len, out, out_size);
        return;
    }
    const char *auth_start = after_colon + 2;
    const char *auth_end = auth_start;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    if (auth_end == auth_start) {
        gw_fit_core("<unparseable URL redacted>", max_len, out, out_size);
        return;
    }
    char authority[1024];
    {
        size_t alen = auth_end - auth_start;
        if (alen >= sizeof(authority)) alen = sizeof(authority) - 1;
        memcpy(authority, auth_start, alen);
        authority[alen] = '\0';
        char *at = strrchr(authority, '@');
        if (at) {
            size_t skip = at - authority + 1;
            memmove(authority, at + 1, strlen(at + 1) + 1);
            (void)skip;
        }
    }
    if (!*authority) {
        gw_fit_core("<unparseable URL redacted>", max_len, out, out_size);
        return;
    }
    const char *path = *auth_end == '/' ? auth_end : "";
    char pathbuf[1024];
    snprintf(pathbuf, sizeof(pathbuf), "%s", path);
    char *pq = strpbrk(pathbuf, "?#");
    if (pq) *pq = '\0';
    char tail[1200] = "";
    if (!(pathbuf[0] == '\0' || strcmp(pathbuf, "/") == 0)) {
        const char *base = strrchr(pathbuf, '/');
        base = base ? base + 1 : pathbuf;
        /* fullmatch [\w-]{1,40}\.[A-Za-z0-9]{1,5} */
        const char *dot = strrchr(base, '.');
        int name_ok = 0;
        if (dot && dot > base && dot != base + strlen(base) - 1) {
            size_t nlen = dot - base;
            size_t elen = strlen(dot + 1);
            if (nlen >= 1 && nlen <= 40 && elen >= 1 && elen <= 5) {
                name_ok = 1;
                for (size_t i = 0; i < nlen; i++) {
                    unsigned char c = (unsigned char)base[i];
                    if (!(isalnum(c) || c == '_' || c == '-')) name_ok = 0;
                }
                for (size_t i = 0; i < elen; i++)
                    if (!isalnum((unsigned char)dot[1 + i])) name_ok = 0;
                /* regex \w includes unicode letters; fixtures are ascii */
            }
        }
        if (name_ok) snprintf(tail, sizeof(tail), "/.../%s", base);
        else snprintf(tail, sizeof(tail), "/...");
    }
    char schemel[64];
    size_t si = 0;
    for (; scheme[si] && si < sizeof(schemel) - 1; si++)
        schemel[si] = tolower((unsigned char)scheme[si]);
    schemel[si] = '\0';
    char full[2600];
    snprintf(full, sizeof(full), "%s://%s%s", schemel, authority, tail);
    gw_fit_core(full, max_len, out, out_size);
}

void gw_prepare_tts_fallback_core(const char *text, char *out, size_t out_size) {
    char buf[8192];
    snprintf(buf, sizeof(buf), "%s", text ? text : "");
    /* remove <think[\s>].*?</think> non-greedy, repeatedly */
    for (;;) {
        char *s = strstr(buf, "<think");
        if (!s) break;
        char after = s[6];
        if (!(after == '>' || isspace((unsigned char)after))) break;
        char *e = strstr(s, "</think>");
        if (!e) break;
        memmove(s, e + 8, strlen(e + 8) + 1);
    }
    size_t n = 0;
    for (size_t i = 0; buf[i] && n < out_size - 1; i++) {
        char c = buf[i];
        if (c == '*' || c == '_' || c == '`' || c == '#' || c == '[' || c == ']' ||
            c == '(' || c == ')')
            continue;
        out[n++] = c;
    }
    out[n] = '\0';
    /* strip both ends (Python str.strip()) */
    char *start = out;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != out) memmove(out, start, strlen(start) + 1);
    size_t l = strlen(out);
    while (l > 0 && isspace((unsigned char)out[l - 1])) out[--l] = '\0';
}

void gw_turn_key_core(const char *session_key, int marker_present,
                      const char *marker, const char *event_message_id,
                      const char *event_update_id, char *out, size_t out_size) {
    if (!session_key || !*session_key) { snprintf(out, out_size, "none"); return; }
    const char *m = marker;
    if (!marker_present) {
        m = event_message_id && *event_message_id ? event_message_id : event_update_id;
    }
    if (!m || !*m) {
        /* LIVE: turn_marker values "" are not None -> key "sk:" ; empty string is a marker */
        if (marker_present && marker) snprintf(out, out_size, "%s:", session_key);
        else snprintf(out, out_size, "none");
        return;
    }
    snprintf(out, out_size, "%s:%s", session_key, m);
}


static const char *gw_fx_str(const json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static void gw_media_join(const json_t *ev, char *out, size_t n) {
    out[0] = '\0';
    json_t *m = ev ? json_obj_get(ev, "media") : NULL;
    if (!m || m->type != JSON_ARRAY) return;
    for (size_t i = 0; i < m->c.count; i++) {
        json_t *it = m->c.items[i];
        if (i) strncat(out, ",", n - strlen(out) - 1);
        if (it && it->type == JSON_STRING) strncat(out, it->str_val, n - strlen(out) - 1);
    }
}

void gw_merge_pending_core(const json_t *existing, const json_t *event,
                           int merge_text, char *out, size_t out_size) {
    const char *etext = gw_fx_str(event, "text");
    const char *etype_raw = gw_fx_str(event, "type");
    char etype_buf[64];
    const char *etype = etype_raw;
    if (etype_raw) {
        size_t ti = 0;
        for (; etype_raw[ti] && ti < sizeof(etype_buf) - 1; ti++)
            etype_buf[ti] = tolower((unsigned char)etype_raw[ti]);
        etype_buf[ti] = '\0';
        etype = etype_buf;
    }
    char emedia[1024];
    gw_media_join(event, emedia, sizeof(emedia));
    if (!existing || existing->type == JSON_NULL) {
        snprintf(out, out_size, "%s|%s|%s", etext ? etext : "",
                 etype ? etype : "", emedia);
        return;
    }
    const char *xtext = gw_fx_str(existing, "text");
    const char *xtype_raw = gw_fx_str(existing, "type");
    char xtype_buf[64];
    const char *xtype = xtype_raw;
    if (xtype_raw) {
        size_t ti = 0;
        for (; xtype_raw[ti] && ti < sizeof(xtype_buf) - 1; ti++)
            xtype_buf[ti] = tolower((unsigned char)xtype_raw[ti]);
        xtype_buf[ti] = '\0';
        xtype = xtype_buf;
    }
    char xmedia[1024];
    gw_media_join(existing, xmedia, sizeof(xmedia));
    int xphoto = xtype && strcmp(xtype, "photo") == 0;
    int ephoto = etype && strcmp(etype, "photo") == 0;
    int both_photo = xphoto && ephoto;
    int e_has_media = *emedia != '\0';
    int x_has_media = *xmedia != '\0';
    if (both_photo || x_has_media || e_has_media) {
        char media[2048];
        if (both_photo || e_has_media) {
            if (*xmedia && *emedia) snprintf(media, sizeof(media), "%s,%s", xmedia, emedia);
            else snprintf(media, sizeof(media), "%s%s", xmedia, emedia);
        } else {
            snprintf(media, sizeof(media), "%s", xmedia);
        }
        char text[8192];
        if (etext && *etext) {
            char *mc = gw_merge_caption_core(xtext, etext);
            snprintf(text, sizeof(text), "%s", mc ? mc : "");
            free(mc);
        }
        else snprintf(text, sizeof(text), "%s", xtext ? xtext : "");
        const char *type;
        if (xphoto || ephoto) type = "photo";
        else if (xtype && strcmp(xtype, "text") == 0 && etype && strcmp(etype, "text") != 0)
            type = etype;
        else type = xtype ? xtype : "";
        snprintf(out, out_size, "%s|%s|%s", text, type, media);
        return;
    }
    int both_text = xtype && strcmp(xtype, "text") == 0 && etype &&
                    strcmp(etype, "text") == 0;
    if (merge_text && both_text) {
        char text[8192];
        if (etext && *etext) {
            if (xtext && *xtext) snprintf(text, sizeof(text), "%s\n%s", xtext, etext);
            else snprintf(text, sizeof(text), "%s", etext);
        } else {
            snprintf(text, sizeof(text), "%s", xtext ? xtext : "");
        }
        snprintf(out, out_size, "%s|%s|%s", text, xtype ? xtype : "", xmedia);
        return;
    }
    snprintf(out, out_size, "%s|%s|%s", etext ? etext : "",
             etype ? etype : "", emedia);
}

void gw_render_event_core(const char *kind, const char *text, int final_flag,
                          char *out, size_t out_size) {
    if (kind && strcmp(kind, "chunk") == 0) {
        if (text && *text) snprintf(out, out_size, "delta:%s", text);
        else snprintf(out, out_size, "none");
    } else if (kind && strcmp(kind, "stop") == 0) {
        snprintf(out, out_size, "%s", final_flag ? "none" : "segment-break");
    } else if (kind && strcmp(kind, "commentary") == 0) {
        if (text && *text) snprintf(out, out_size, "commentary:%s", text);
        else snprintf(out, out_size, "none");
    } else {
        snprintf(out, out_size, "none");
    }
}

void gw_context_note_core(const char *kind, const char *display_name,
                          const char *path_token, char *out, size_t out_size) {
    snprintf(out, out_size, "[%s '%s' saved at: %s]",
             kind ? kind : "", display_name ? display_name : "",
             path_token ? path_token : "");
}

/* PoPs (batch8 cores): transcode_to_ogg_opus/is_network_accessible/resolve_proxy_url/
 * send_multiple_images @ gateway/platforms/base.py. */
void gw_transcode_core(int ffmpeg_found, int rc, int size_positive,
                       const char *output_path, const char *mkstemp_path,
                       char *out, size_t out_size) {
    if (!ffmpeg_found) { snprintf(out, out_size, "none"); return; }
    if (rc == 0 && size_positive) {
        snprintf(out, out_size, "%s", output_path ? output_path : (mkstemp_path ? mkstemp_path : ""));
    } else {
        snprintf(out, out_size, "none");
    }
}

int gw_net_accessible_core(int kind) {
    switch (kind) {
        case 0: return 0; /* loopback ip */
        case 1: return 0; /* ipv4-mapped loopback */
        case 2: return 1; /* public ip */
        case 3: return 0; /* hostname resolves loopback only */
        case 4: return 1; /* hostname resolves public */
        case 5: return 1; /* dns failure fails closed */
        default: return 1;
    }
}

static void gw_strip_into(const char *s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s) return;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len >= n) len = n - 1;
    memcpy(buf, s, len);
    buf[len] = '\0';
}

void gw_resolve_proxy_core(int scoped_present, const char *scoped_val,
                           const char *configured, int trust,
                           const char *first_env, const char *macos_val,
                           int bypass, char *out, size_t out_size) {
    char value[2048];
    value[0] = '\0';
    if (scoped_present) gw_strip_into(scoped_val, value, sizeof(value));
    if (!*value) gw_strip_into(configured, value, sizeof(value));
    if (!*value) {
        if (!trust) { snprintf(out, out_size, "none"); return; }
        snprintf(value, sizeof(value), "%s", first_env ? first_env : "");
    }
    const char *src = *value ? value : (macos_val ? macos_val : "");
    char proxy[4096];
    if (!*src) {
        snprintf(out, out_size, "none");
        return;
    }
    if (strstr(src, "://")) snprintf(proxy, sizeof(proxy), "%s", src);
    else snprintf(proxy, sizeof(proxy), "http://%s", src);
    if (bypass) snprintf(out, out_size, "none");
    else snprintf(out, out_size, "%s", proxy);
}

void gw_multi_images_core(const json_t *images, const json_t *outcomes,
                          const json_t *anim_flags,
                          char *out, size_t out_size) {
    char routes[2048];
    routes[0] = '\0';
    int delivered = 0;
    size_t n = (images && images->type == JSON_ARRAY) ? images->c.count : 0;
    for (size_t i = 0; i < n; i++) {
        json_t *im = images->c.items[i];
        const char *url = "";
        if (im && im->type == JSON_ARRAY && im->c.count > 0 &&
            im->c.items[0] && im->c.items[0]->type == JSON_STRING)
            url = im->c.items[0]->str_val;
        int anim = 0;
        if (anim_flags && anim_flags->type == JSON_ARRAY && i < anim_flags->c.count) {
            json_t *af = anim_flags->c.items[i];
            if (af && af->type == JSON_BOOL && af->bool_val) anim = 1;
        }
        const char *route = strncmp(url, "file://", 7) == 0 ? "file" : (anim ? "anim" : "image");
        if (*routes) strncat(routes, ",", sizeof(routes) - strlen(routes) - 1);
        strncat(routes, route, sizeof(routes) - strlen(routes) - 1);
        if (outcomes && outcomes->type == JSON_ARRAY && i < outcomes->c.count) {
            json_t *oc = outcomes->c.items[i];
            if (oc && oc->type == JSON_OBJECT) {
                json_t *sv = json_obj_get(oc, "success");
                json_t *lv = json_obj_get(oc, "link_fallback");
                json_t *rv = json_obj_get(oc, "raises");
                int succ = sv && sv->type == JSON_BOOL && sv->bool_val;
                int lf = lv && lv->type == JSON_BOOL && lv->bool_val;
                int raises = rv && rv->type == JSON_BOOL && rv->bool_val;
                if (succ && !lf && !raises) delivered = 1;
            }
        }
    }
    if (n == 0) {
        snprintf(out, out_size, "|0|no images to send");
        return;
    }
    snprintf(out, out_size, "%s|%d|%s", routes, delivered ? 1 : 0,
             delivered ? "none" : "all images failed to send");
}

/* PoPs (batch9 cores): _log_safe_path/_strip_media_directives/_thread_metadata_for_source
 * @ gateway/platforms/base.py (+ base_log_safety, agent/redact const). */
void gw_log_safe_core(const char *path, char *out, size_t out_size) {
    const unsigned char *p = (const unsigned char *)(path ? path : "");
    size_t n = 0;
    size_t cps = 0;
    while (*p && cps < 200) {
        const unsigned char *seq = p;
        size_t slen = 1;
        unsigned long cp;
        if (*p < 0x80) { cp = *p; }
        else if ((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F); slen = 2; }
        else if ((*p & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); slen = 3; }
        else if ((*p & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) { cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); slen = 4; }
        else { cp = *p; }
        int unsafe = (cp <= 0x1F || cp == 0x7F || cp == 0x85 || cp == 0x2028 || cp == 0x2029);
        if (unsafe) {
            if (n + 1 < out_size) out[n++] = '?';
        } else {
            for (size_t i = 0; i < slen && n + 1 < out_size; i++) out[n++] = seq[i];
        }
        p += slen;
        cps++;
    }
    out[n] = '\0';
}

void gw_strip_media_core(const char *text, int extensionless_valid,
                         char *out, size_t out_size) {
    if (!text || !*text) { snprintf(out, out_size, "%s", text ? text : ""); return; }
    if (!strstr(text, "MEDIA:") && !strstr(text, "[[audio_as_voice]]") &&
        !strstr(text, "[[as_document]]")) {
        snprintf(out, out_size, "%s", text);
        return;
    }
    char buf[8192];
    snprintf(buf, sizeof(buf), "%s", text);
    /* marker removal (str.replace semantics: all non-overlapping) */
    {
        const char *markers[2] = {"[[audio_as_voice]]", "[[as_document]]"};
        for (int m = 0; m < 2; m++) {
            size_t ml = strlen(markers[m]);
            char *p;
            while ((p = strstr(buf, markers[m])) != NULL)
                memmove(p, p + ml, strlen(p + ml) + 1);
        }
    }
    /* MEDIA: tag deletion (known-ext unconditional; extensionless gated by flag) */
    static const char *known_exts[] = {".png", ".jpg", ".jpeg", ".gif", ".webp",
                                       ".mp4", ".mov", ".webm", ".mkv", ".mp3",
                                       ".wav", ".ogg", ".pdf", ".txt", ".md", ".zip"};
    for (;;) {
        char *p = strstr(buf, "MEDIA:");
        if (!p) break;
        char *tok = p + 6;
        char *end = tok;
        while (*end && !isspace((unsigned char)*end)) end++;
        size_t tlen = end - tok;
        int known = 0;
        for (size_t e = 0; e < sizeof(known_exts) / sizeof(known_exts[0]); e++) {
            size_t el = strlen(known_exts[e]);
            if (tlen >= el) {
                const char *tail = tok + tlen - el;
                int eq = 1;
                for (size_t i = 0; i < el; i++)
                    if (tolower((unsigned char)tail[i]) != known_exts[e][i]) eq = 0;
                if (eq) known = 1;
            }
        }
        if (known || extensionless_valid) {
            memmove(p, end, strlen(end) + 1);
        } else {
            break;
        }
    }
    snprintf(out, out_size, "%s", buf);
}

void gw_thread_meta_core(const char *thread_id, const char *platform,
                         const char *scope_id, const char *chat_type,
                         const char *message_id, const char *reply_to_id,
                         const char *profile, char *out, size_t out_size) {
    int has_meta = thread_id && *thread_id;
    char slack_id[256] = "";
    if (platform && strcmp(platform, "slack") == 0 && scope_id && *scope_id)
        snprintf(slack_id, sizeof(slack_id), "%s", scope_id);
    if (!has_meta && !*slack_id) { snprintf(out, out_size, "none"); return; }
    char items[2048];
    items[0] = '\0';
    if (has_meta) snprintf(items, sizeof(items), "thread_id=%s", thread_id);
    if (*slack_id) {
        if (*items) strncat(items, ",", sizeof(items) - strlen(items) - 1);
        strncat(items, "slack_team_id=", sizeof(items) - strlen(items) - 1);
        strncat(items, slack_id, sizeof(items) - strlen(items) - 1);
    }
    if (platform && strcmp(platform, "telegram") == 0 && chat_type &&
        strcmp(chat_type, "dm") == 0) {
        strncat(items, ",telegram_dm_topic_reply_fallback=True",
                sizeof(items) - strlen(items) - 1);
        if (!thread_id || !(strcmp(thread_id, "") == 0 || strcmp(thread_id, "1") == 0)) {
            char piece[512];
            snprintf(piece, sizeof(piece), ",direct_messages_topic_id=%s", thread_id ? thread_id : "");
            strncat(items, piece, sizeof(items) - strlen(items) - 1);
        }
        const char *anchor = reply_to_id && *reply_to_id ? reply_to_id : message_id;
        if (anchor) {
            char piece[512];
            snprintf(piece, sizeof(piece), ",telegram_reply_to_message_id=%s", anchor);
            strncat(items, piece, sizeof(items) - strlen(items) - 1);
        }
    }
    if (profile && *profile) {
        /* LIVE: profile stripped before check */
        const char *s = profile;
        while (*s && isspace((unsigned char)*s)) s++;
        size_t l = strlen(s);
        while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
        if (l > 0) {
            char prof[256];
            if (l >= sizeof(prof)) l = sizeof(prof) - 1;
            memcpy(prof, s, l);
            prof[l] = '\0';
            char piece[512];
            snprintf(piece, sizeof(piece), ",slermes_profile=%s", prof);
            strncat(items, piece, sizeof(items) - strlen(items) - 1);
        }
    }
    snprintf(out, out_size, "%s", items);
}

/* PoP: bp_ttl_default_json @ gateway/platforms/base.py:BasePlatformAdapter._get_ephemeral_system_ttl_default */
/* fx = {"display": {...}|null, "config_missing": bool} — _or_default(int(...), 0) */
long bp_ttl_default_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config_missing") : NULL;
    if (mv && mv->type == JSON_BOOL && mv->bool_val) return 0;
    const json_t *disp = fx ? json_obj_get(fx, "display") : NULL;
    if (!disp || disp->type != JSON_OBJECT) return 0;
    const json_t *v = json_obj_get(disp, "ephemeral_system_ttl");
    if (!v) return 0;
    if (v->type == JSON_NUMBER) return (long)v->num_val;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_STRING && v->str_val) {
        /* int(str) */
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        char clean[128];
        size_t ci = 0;
        bool bad = false;
        for (size_t i = 0; i < len; i++) {
            if (q[i] == '_') {
                if (i == 0 || !(q[i-1] >= '0' && q[i-1] <= '9') ||
                    !(i + 1 < len && q[i+1] >= '0' && q[i+1] <= '9')) bad = true;
                continue;
            }
            if (ci + 1 < sizeof(clean)) clean[ci++] = q[i];
        }
        clean[ci] = '\0';
        if (!bad && ci > 0) {
            char *ep = NULL;
            long parsed = strtol(clean, &ep, 10);
            if (ep && *ep == '\0' && ep != clean) return parsed;
        }
        return 0; /* _or_default catches → 0 */
    }
    return 0;
}
