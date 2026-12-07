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


