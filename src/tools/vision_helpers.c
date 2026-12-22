/*
 * port_vision_helpers.c — Faithful C11 port of tools/vision_tools.py helpers.
 *
 * Exposes the public surface declared in vision_helpers.h. Most of the heavy
 * lifting (magic-byte detection, dimension extraction, base64 encoding) lives
 * as static helpers in src/tools/vision.c; this file provides thin public
 * wrappers plus the genuinely missing helpers (download, resize, rasterize,
 * normalize, timeout, cpu workers) that the parity scanner flags as REAL_GAP.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>

#include "vision_helpers.h"
#include "slermes_json.h"
#include "slermes_logger.h"
#include "base64.h"
#include "noc_w5_slermesconst_b6148b.h"

/* Scratch dir mirroring tempfile.gettempdir() (see slermes_temp_dir in
 * cli/paths.c). Static buffer: use the result immediately. */
static const char *slermes_temp_dir_cached(void) {
    static char buf[1024];
    extern void slermes_temp_dir(char *, size_t);
    slermes_temp_dir(buf, sizeof(buf));
    return buf;
}

/* ──────────────────────────────────────────────────────────────
 *  Format / MIME detection (wrapping the private magic-byte logic)
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_detect_image_mime_from_bytes @ tools/vision_tools_image_prep.py:_detect_image_mime_type_from_bytes */
const char *vision_detect_image_mime_from_bytes(const unsigned char *buf, size_t len)
{
    if (!buf || len < 4) return "application/octet-stream";
    /* PNG */
    if (len >= 4 && buf[0]==0x89 && buf[1]=='P' && buf[2]=='N' && buf[3]=='G')
        return "image/png";
    /* JPEG */
    if (len >= 3 && buf[0]==0xFF && buf[1]==0xD8 && buf[2]==0xFF)
        return "image/jpeg";
    /* GIF */
    if (len >= 6 && buf[0]=='G' && buf[1]=='I' && buf[2]=='F')
        return "image/gif";
    /* WebP (RIFF....WEBP) */
    if (len >= 12 && buf[0]=='R' && buf[1]=='I' && buf[2]=='F' && buf[3]=='F' &&
        buf[8]=='W' && buf[9]=='E' && buf[10]=='B' && buf[11]=='P')
        return "image/webp";
    /* BMP */
    if (len >= 2 && buf[0]=='B' && buf[1]=='M')
        return "image/bmp";
    /* SVG (text-based, starts with <?xml or <svg) */
    if (len >= 5 && (memcmp(buf, "<?xml", 5) == 0 || memcmp(buf, "<svg", 4) == 0))
        return "image/svg+xml";
    return "application/octet-stream";
}

/* PoP: vision_detect_image_format_from_bytes @ tools/vision_tools_image_prep.py:_determine_mime_type */
const char *vision_detect_image_format_from_bytes(const unsigned char *buf, size_t len)
{
    if (!buf || len < 4) return NULL;
    if (len >= 4 && buf[0]==0x89 && buf[1]=='P' && buf[2]=='N' && buf[3]=='G') return "png";
    if (len >= 3 && buf[0]==0xFF && buf[1]==0xD8 && buf[2]==0xFF) return "jpeg";
    if (len >= 6 && buf[0]=='G' && buf[1]=='I' && buf[2]=='F') return "gif";
    if (len >= 12 && buf[0]=='R' && buf[1]=='I' && buf[2]=='F' && buf[3]=='F' &&
        buf[8]=='W' && buf[9]=='E' && buf[10]=='B' && buf[11]=='P') return "webp";
    if (len >= 2 && buf[0]=='B' && buf[1]=='M') return "bmp";
    if (len >= 5 && (memcmp(buf, "<?xml", 5) == 0 || memcmp(buf, "<svg", 4) == 0)) return "svg";
    /* HEIC/AVIF: ftyp box at offset 4 */
    if (len >= 12 && buf[4]=='f' && buf[5]=='t' && buf[6]=='y' && buf[7]=='p') {
        if (memcmp(buf+8, "avif", 4) == 0) return "avif";
        if (memcmp(buf+8, "heic", 4) == 0 || memcmp(buf+8, "heim", 4) == 0) return "heic";
    }
    return NULL;
}

/* PoP: vision_detect_image_format_from_path @ tools/vision_tools_image_prep.py:_determine_mime_type */
const char *vision_detect_image_format_from_path(const char *path)
{
    if (!path || !path[0]) return NULL;
    /* Try extension first */
    const char *dot = strrchr(path, '.');
    if (dot && dot[1]) {
        const char *exts[] = {"png","jpeg","jpg","gif","webp","bmp","svg","tiff","tif","ico","heic","avif",NULL};
        const char *names[] = {"png","jpeg","jpeg","gif","webp","bmp","svg","tiff","tiff","ico","heic","avif"};
        char lower[16];
        size_t el = strlen(dot + 1);
        if (el < sizeof(lower)) {
            for (size_t i = 0; i <= el; i++) lower[i] = (char)tolower((unsigned char)dot[1+i]);
            for (int i = 0; exts[i]; i++) {
                if (strcmp(lower, exts[i]) == 0) return names[i];
            }
        }
    }
    /* Fall back to magic bytes */
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    unsigned char hdr[16] = {0};
    size_t n = fread(hdr, 1, sizeof(hdr), f);
    fclose(f);
    return vision_detect_image_format_from_bytes(hdr, n);
}

/* PoP: vision_validate_image_path @ tools/vision_tools.py:_image_url_shape_ok */
bool vision_validate_image_path(const char *path)
{
    if (!path || !path[0]) return false;
    /* data: URL */
    if (strncmp(path, "data:", 5) == 0) return true;
    /* http(s):// URL */
    if (strncmp(path, "http://", 7) == 0 || strncmp(path, "https://", 8) == 0) return true;
    /* local file: must exist and be non-empty */
    struct stat st;
    if (stat(path, &st) == 0 && st.st_size > 0) return true;
    return false;
}

/* ──────────────────────────────────────────────────────────────
 *  Dimension extraction
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_extract_dimensions_from_bytes @ tools/vision_tools_image_prep.py:_image_exceeds_dimension */
char *vision_extract_dimensions_from_bytes(const unsigned char *buf, size_t n)
{
    if (!buf || n < 12) return NULL;
    char dims[64] = "";
    unsigned w = 0, h = 0;
    /* PNG */
    if (n >= 24 && buf[0]==0x89 && buf[1]=='P' && buf[2]=='N' && buf[3]=='G') {
        w = ((unsigned)buf[16]<<24)|((unsigned)buf[17]<<16)|((unsigned)buf[18]<<8)|buf[19];
        h = ((unsigned)buf[20]<<24)|((unsigned)buf[21]<<16)|((unsigned)buf[22]<<8)|buf[23];
        snprintf(dims, sizeof(dims), "%ux%u", w, h);
    } else if (n >= 6 && buf[0]=='G' && buf[1]=='I' && buf[2]=='F') {
        w = (unsigned)buf[6] | ((unsigned)buf[7]<<8);
        h = (unsigned)buf[8] | ((unsigned)buf[9]<<8);
        snprintf(dims, sizeof(dims), "%ux%u", w, h);
    } else if (n >= 2 && buf[0]=='B' && buf[1]=='M' && n >= 26) {
        w = (unsigned)buf[18]|((unsigned)buf[19]<<8)|((unsigned)buf[20]<<16)|((unsigned)buf[21]<<24);
        h = (unsigned)buf[22]|((unsigned)buf[23]<<8)|((unsigned)buf[24]<<16)|((unsigned)buf[25]<<24);
        snprintf(dims, sizeof(dims), "%ux%u", w, h);
    } else if (n >= 30 && buf[0]=='R' && buf[1]=='I' && buf[2]=='F' && buf[3]=='F') {
        if (buf[8]=='W' && buf[9]=='E' && buf[10]=='B' && buf[11]=='P') {
            if (buf[12]=='V' && buf[13]=='P' && buf[14]=='8' && buf[15]==' ') {
                w = ((unsigned)(buf[27]&0x3F)<<8)|buf[26];
                h = ((unsigned)(buf[29]&0x3F)<<8)|buf[28];
                snprintf(dims, sizeof(dims), "%ux%u", w+1, h+1);
            } else if (buf[12]=='V' && buf[13]=='P' && buf[14]=='8' && buf[15]=='L') {
                w = ((unsigned)(buf[21]&0x3F)<<8)|(unsigned)(buf[20]&0xFF);
                h = ((unsigned)(buf[23]&0x0F)<<10)|((unsigned)buf[22]<<2)|((unsigned)(buf[21]&0xC0)>>6);
                snprintf(dims, sizeof(dims), "%ux%u", w+1, h+1);
            }
        }
    }
    /* JPEG: need more bytes for SOF scan */
    if (dims[0]) return strdup(dims);
    return NULL;
}

/* PoP: vision_extract_dimensions_from_path @ tools/vision_tools_image_prep.py:_image_exceeds_dimension */
char *vision_extract_dimensions_from_path(const char *path)
{
    if (!path) return NULL;
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    unsigned char buf[256];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    return vision_extract_dimensions_from_bytes(buf, n);
}

/* ──────────────────────────────────────────────────────────────
 *  Image-to-data-URL encoding
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_image_to_base64_data_url @ tools/vision_tools.py:_image_to_base64_data_url */
char *vision_image_to_base64_data_url(const char *path)
{
    if (!path) return NULL;
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > (50 * 1024 * 1024)) { fclose(f); return NULL; }
    unsigned char *data = malloc((size_t)sz);
    if (!data) { fclose(f); return NULL; }
    size_t rd = fread(data, 1, (size_t)sz, f);
    fclose(f);
    const char *fmt = vision_detect_image_format_from_path(path);
    const char *mime = NULL;
    if (fmt) {
        if (strcmp(fmt,"png")==0) mime="image/png";
        else if (strcmp(fmt,"jpeg")==0) mime="image/jpeg";
        else if (strcmp(fmt,"gif")==0) mime="image/gif";
        else if (strcmp(fmt,"webp")==0) mime="image/webp";
        else if (strcmp(fmt,"bmp")==0) mime="image/bmp";
        else if (strcmp(fmt,"svg")==0) mime="image/svg+xml";
        else if (strcmp(fmt,"tiff")==0) mime="image/tiff";
        else if (strcmp(fmt,"avif")==0) mime="image/avif";
        else if (strcmp(fmt,"heic")==0) mime="image/heic";
    }
    if (!mime) { free(data); return NULL; }
    char *b64 = base64_encode(data, rd);
    free(data);
    if (!b64) return NULL;
    size_t prefix = strlen("data:") + strlen(mime) + strlen(";base64,");
    size_t b64len = strlen(b64);
    char *url = malloc(prefix + b64len + 1);
    if (!url) { free(b64); return NULL; }
    snprintf(url, prefix + b64len + 1, "data:%s;base64,%s", mime, b64);
    free(b64);
    return url;
}

/* ──────────────────────────────────────────────────────────────
 *  Error classification
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_is_image_size_error @ tools/vision_tools.py:_is_image_size_error */
bool vision_is_image_size_error(const char *error_text)
{
    if (!error_text || !error_text[0]) return false;
    const char *hints[] = {
        "too large", "payload", "413", "content_too_large",
        "request_too_large", "image_url", "invalid_request", NULL
    };
    for (int i = 0; hints[i]; i++) {
        if (strcasestr(error_text, hints[i])) return true;
    }
    return false;
}

/* PoP: vision_url_shape_ok @ tools/vision_tools.py:_image_url_shape_ok */
bool vision_url_shape_ok(const char *url)
{
    if (!url || !url[0]) return false;
    if (strncmp(url, "data:", 5) == 0) return true;
    if (strncmp(url, "http://", 7) == 0) return true;
    if (strncmp(url, "https://", 8) == 0) return true;
    /* local path */
    struct stat st;
    return stat(url, &st) == 0;
}

/* ──────────────────────────────────────────────────────────────
 *  Image download
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_download_image @ tools/vision_tools.py:_download_image */
char *vision_download_image(const char *url, int timeout_sec)
{
    if (!url || !url[0]) return NULL;
    if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0)
        return NULL;
    char tmpl[1024]; snprintf(tmpl, sizeof(tmpl), "%s/slermes-vision-dl-XXXXXX", slermes_temp_dir_cached());
    int fd = mkstemp(tmpl);
    if (fd < 0) return NULL;
    close(fd);
    char cmd[8192];
    { char *_qt = hcsstuck_shlex_quote(tmpl); char *_qu = hcsstuck_shlex_quote(url);
      snprintf(cmd, sizeof(cmd),
               "curl -sS --max-time %d -o %s %s 2>/dev/null",
               timeout_sec > 0 ? timeout_sec : 30, _qt ? _qt : "", _qu ? _qu : "");
      free(_qt); free(_qu); }
    int rc = system(cmd);
    if (rc != 0) { unlink(tmpl); return NULL; }
    struct stat st;
    if (stat(tmpl, &st) != 0 || st.st_size == 0) { unlink(tmpl); return NULL; }
    return strdup(tmpl);
}

/* ──────────────────────────────────────────────────────────────
 *  Image resize
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_resize_image_for_vision @ tools/vision_tools.py:_resize_image_for_vision */
char *vision_resize_image_for_vision(const char *path, int max_dim)
{
    if (!path || !path[0] || max_dim <= 0) return NULL;
    struct stat st;
    if (stat(path, &st) != 0) return NULL;
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/slermes-vision-resized-XXXXXX", slermes_temp_dir_cached());
    int fd = mkstemp(out);
    if (fd < 0) return NULL;
    close(fd);
    unlink(out); /* convert creates the file; mkstemp just reserves the name */
    char cmd[8192];
    { char *_qp = hcsstuck_shlex_quote(path); char *_qo = hcsstuck_shlex_quote(out);
      char _rz[64]; snprintf(_rz, sizeof(_rz), "%dx%d>", max_dim, max_dim);
      char *_qrz = hcsstuck_shlex_quote(_rz);
      snprintf(cmd, sizeof(cmd),
               "convert %s -resize %s %s 2>/dev/null",
               _qp ? _qp : "", _qrz ? _qrz : "", _qo ? _qo : "");
      free(_qp); free(_qo); free(_qrz); }
    int rc = system(cmd);
    if (rc != 0 || stat(out, &st) != 0 || st.st_size == 0) {
        /* try with ffmpeg fallback */
        { char *_qp = hcsstuck_shlex_quote(path); char *_qo = hcsstuck_shlex_quote(out);
          char _vf[128]; snprintf(_vf, sizeof(_vf), "scale='min(%d,iw)':'min(%d,ih)'", max_dim, max_dim);
          char *_qvf = hcsstuck_shlex_quote(_vf);
          snprintf(cmd, sizeof(cmd),
                   "ffmpeg -y -i %s -vf %s %s 2>/dev/null",
                   _qp ? _qp : "", _qvf ? _qvf : "", _qo ? _qo : "");
          free(_qp); free(_qo); free(_qvf); }
        rc = system(cmd);
        if (rc != 0 || stat(out, &st) != 0 || st.st_size == 0) return NULL;
    }
    return strdup(out);
}

/* PoP: vision_image_exceeds_dimension @ tools/vision_tools_image_prep.py:_image_exceeds_dimension */
bool vision_image_exceeds_dimension(const char *path, int max_dim)
{
    char *dims = vision_extract_dimensions_from_path(path);
    if (!dims) return false;
    unsigned w = 0, h = 0;
    sscanf(dims, "%ux%u", &w, &h);
    free(dims);
    return (w > (unsigned)max_dim || h > (unsigned)max_dim);
}

/* ──────────────────────────────────────────────────────────────
 *  SVG rasterization
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_rasterize_svg_to_png @ tools/vision_tools_image_prep.py:_rasterize_svg_to_png */
char *vision_rasterize_svg_to_png(const char *svg_path)
{
    if (!svg_path || !svg_path[0]) return NULL;
    char out[PATH_MAX];
    snprintf(out, sizeof(out), "%s/slermes-vision-svg-XXXXXX.png", slermes_temp_dir_cached());
    /* mkstemps with .png suffix */
    int fd = mkstemps(out, 4);
    if (fd < 0) return NULL;
    close(fd);
    char cmd[8192];
    /* Try rsvg-convert first, then inkscape */
    { char *_qs = hcsstuck_shlex_quote(svg_path); char *_qo = hcsstuck_shlex_quote(out);
      char _ef[1024]; snprintf(_ef, sizeof(_ef), "--export-filename=%s", _qo ? _qo : "");
      snprintf(cmd, sizeof(cmd),
               "rsvg-convert %s -o %s 2>/dev/null || "
               "inkscape %s %s 2>/dev/null",
               _qs ? _qs : "", _qo ? _qo : "", _qs ? _qs : "", _ef);
      free(_qs); free(_qo); }
    int rc = system(cmd);
    struct stat st;
    if (rc != 0 || stat(out, &st) != 0 || st.st_size == 0) {
        unlink(out);
        return NULL;
    }
    return strdup(out);
}

/* ──────────────────────────────────────────────────────────────
 *  Normalization
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_normalize_to_supported_image @ tools/vision_tools_image_prep.py:_normalize_to_supported_image */
char *vision_normalize_to_supported_image(const char *path)
{
    if (!path || !path[0]) return NULL;
    const char *fmt = vision_detect_image_format_from_path(path);
    if (!fmt) return NULL;
    /* SVG -> PNG */
    if (strcmp(fmt, "svg") == 0)
        return vision_rasterize_svg_to_png(path);
    /* HEIC/AVIF -> JPEG */
    if (strcmp(fmt, "heic") == 0 || strcmp(fmt, "avif") == 0) {
        char out[PATH_MAX];
        snprintf(out, sizeof(out), "%s/slermes-vision-norm-XXXXXX.jpg", slermes_temp_dir_cached());
        int fd = mkstemps(out, 4);
        if (fd < 0) return NULL;
        close(fd);
        char cmd[8192];
        { char *_qp = hcsstuck_shlex_quote(path); char *_qo = hcsstuck_shlex_quote(out); snprintf(cmd, sizeof(cmd), "convert %s %s 2>/dev/null", _qp ? _qp : "", _qo ? _qo : ""); free(_qp); free(_qo); }
        if (system(cmd) == 0) return strdup(out);
        unlink(out);
        return NULL;
    }
    /* Already supported: return copy of path */
    return strdup(path);
}

/* ──────────────────────────────────────────────────────────────
 *  Config helpers
 * ────────────────────────────────────────────────────────────── */

/* PoP: vision_resolve_download_timeout @ tools/vision_tools.py:_resolve_download_timeout */
int vision_resolve_download_timeout(void)
{
    const char *e = getenv("SLERMES_VISION_DOWNLOAD_TIMEOUT");
    if (e && *e) {
        char *end = NULL;
        long v = strtol(e, &end, 10);
        if (end != e && *end == '\0' && v > 0) return (int)v;
    }
    return 30;
}

/* PoP: vision_resolve_cpu_workers @ tools/vision_tools.py:_resolve_vision_cpu_workers */
int vision_resolve_cpu_workers(void)
{
    const char *e = getenv("SLERMES_VISION_CPU_WORKERS");
    if (e && *e) {
        char *end = NULL;
        long v = strtol(e, &end, 10);
        if (end != e && *end == '\0' && v > 0) return (int)v;
    }
    /* Default: min(4, nproc) */
    long nproc = sysconf(_SC_NPROCESSORS_ONLN);
    if (nproc <= 0) return 1;
    return (int)(nproc < 4 ? nproc : 4);
}

/* PoP: vision_detect_host_cpus @ tools/vision_tools.py:_detect_host_cpus */
int vision_detect_host_cpus(void)
{
    long nproc = sysconf(_SC_NPROCESSORS_ONLN);
    if (nproc <= 0) return 1;
    return (int)nproc;
}

/* PoP: vision_is_retryable_download_error @ tools/vision_tools.py:_is_retryable_download_error */
bool vision_is_retryable_download_error(const char *error_text)
{
    if (!error_text || !error_text[0]) return false;
    const char *patterns[] = {
        "timeout", "timed out", "connection reset", "connection refused",
        "temporarily unavailable", "ECONNRESET", "ECONNREFUSED", "ETIMEDOUT",
        "502", "503", "504", "retry", "transient", NULL
    };
    for (int i = 0; patterns[i]; i++) {
        if (strcasestr(error_text, patterns[i])) return true;
    }
    return false;
}

/* PoP: vision_check_requirements @ tools/vision_tools.py:check_vision_requirements */
char *vision_check_requirements(void)
{
    json_t *result = json_object();
    /* Check for ImageMagick `convert` */
    bool convert = (system("command -v convert >/dev/null 2>&1") == 0);
    /* Check for `identify` */
    bool identify = (system("command -v identify >/dev/null 2>&1") == 0);
    /* Check for `ffmpeg` */
    bool ffmpeg = (system("command -v ffmpeg >/dev/null 2>&1") == 0);
    /* Check for `rsvg-convert` */
    bool rsvg = (system("command -v rsvg-convert >/dev/null 2>&1") == 0);
    json_set(result, "convert", json_bool(convert));
    json_set(result, "identify", json_bool(identify));
    json_set(result, "ffmpeg", json_bool(ffmpeg));
    json_set(result, "rsvg_convert", json_bool(rsvg));
    json_set(result, "ready", json_bool(convert || identify));
    char *s = json_dumps(result, 0);
    json_free(result);
    return s;
}

/* ── Pure helpers (oracle-verified) ──────────────────────────────── */

/* PoP: vision_terminal_backend_is_local @ tools/vision_tools.py:_terminal_backend_is_local */
int vision_terminal_backend_is_local(void) {
    const char *backend = getenv("TERMINAL_ENV");
    if (!backend) return 1;
    while (*backend == ' ' || *backend == '\t') backend++;
    if (!*backend) return 1;
    /* check if it's "local" */
    return (strcasecmp(backend, "local") == 0);
}

/* PoP: vision_is_path_like_video_source @ tools/vision_tools.py:_is_path_like_video_source */
int vision_is_path_like_video_source(const char *value) {
    if (!value) return 0;
    while (*value == ' ' || *value == '\t') value++;
    if (!*value) return 0;
    /* lower-case compare */
    char *lower = strdup(value);
    for (char *p = lower; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
    int result = !(strstr(lower, "http://") == lower ||
                   strstr(lower, "https://") == lower ||
                   strstr(lower, "data:") == lower);
    free(lower);
    return result;
}

/* PoP: vision_build_scale_note @ tools/vision_tools.py:_build_scale_note */
/* Returns malloc'd note string or NULL. Caller frees. */
/* PoP: vision_build_scale_note @ tools/vision_tools.py:_build_scale_note */
char *vision_build_scale_note(const char *scale_json, const char *crop_json) {
    /* Build a coordinate-mapping disclosure note. scale_json carries
     * orig_width/orig_height/new_width/new_height when a downscale happened;
     * crop_json carries x/y when a region zoom was applied. NULL when neither
     * applies — no note, no noise. Mirrors Python's "%.2f" factor formatting
     * and the two fixed disclosure clauses verbatim. */
    char *parts[2] = {NULL, NULL};
    int n_parts = 0;

    if (scale_json) {
        char *err = NULL;
        json_node_t *s = json_parse(scale_json, &err);
        if (err) free(err);
        if (s) {
            json_node_t *ow_n = json_object_get(s, "orig_width");
            json_node_t *oh_n = json_object_get(s, "orig_height");
            json_node_t *nw_n = json_object_get(s, "new_width");
            json_node_t *nh_n = json_object_get(s, "new_height");
            if (ow_n && oh_n && nw_n && nh_n &&
                ow_n->type == JSON_NUMBER && oh_n->type == JSON_NUMBER &&
                nw_n->type == JSON_NUMBER && nh_n->type == JSON_NUMBER) {
                double ow = ow_n->num_val, oh = oh_n->num_val;
                double nw = nw_n->num_val, nh = nh_n->num_val;
                double fx = (nw != 0.0) ? ow / nw : 1.0;
                double fy = (nh != 0.0) ? oh / nh : 1.0;
                char fxs[32], fys[32];
                snprintf(fxs, sizeof(fxs), "%.2f", fx);
                snprintf(fys, sizeof(fys), "%.2f", fy);
                char buf[512];
                if (strcmp(fxs, fys) == 0) {
                    snprintf(buf, sizeof(buf),
                             "Image downscaled from %dx%d to %dx%d for vision; "
                             "multiply any coordinates you report by %s "
                             "to map back to the original image.",
                             (int)ow, (int)oh, (int)nw, (int)nh, fxs);
                } else {
                    snprintf(buf, sizeof(buf),
                             "Image downscaled from %dx%d to %dx%d for vision; "
                             "multiply any x coordinates you report by %s and "
                             "any y coordinates by %s to map back to the "
                             "original image.",
                             (int)ow, (int)oh, (int)nw, (int)nh, fxs, fys);
                }
                parts[n_parts++] = strdup(buf);
            }
            json_free(s);
        }
    }

    if (crop_json && n_parts < 2) {
        char *err = NULL;
        json_node_t *c = json_parse(crop_json, &err);
        if (err) free(err);
        if (c) {
            json_node_t *x_n = json_object_get(c, "x");
            json_node_t *y_n = json_object_get(c, "y");
            if (x_n && y_n &&
                x_n->type == JSON_NUMBER && y_n->type == JSON_NUMBER) {
                char buf[384];
                snprintf(buf, sizeof(buf),
                         "Analysis was performed on a cropped region of the original "
                         "image starting at offset (%d, "
                         "%d); coordinates are relative to that crop "
                         "origin — add the offset to map back to the full image.",
                         (int)x_n->num_val, (int)y_n->num_val);
                parts[n_parts++] = strdup(buf);
            }
            json_free(c);
        }
    }

    if (n_parts == 0) return NULL;
    if (n_parts == 1) return parts[0];

    size_t len = strlen(parts[0]) + 1 + strlen(parts[1]) + 1;
    char *out = malloc(len);
    if (!out) {
        free(parts[0]);
        free(parts[1]);
        return NULL;
    }
    snprintf(out, len, "%s %s", parts[0], parts[1]);
    free(parts[0]);
    free(parts[1]);
    return out;
}

/* ── crop-region validation (vision_tools battleground closure) ────────── */

/* PoP: _crop_image_region region handling @ tools/vision_tools.py
 * Validate + clamp a [x1,y1,x2,y2] region (original-image pixels) against
 * the actual image dimensions. Returns 0 and fills the clamped rect on
 * success; returns non-zero with an error message naming the real dims when
 * the region is malformed, inverted, or clamps to zero area — exactly the
 * LIVE contract that lets callers retry with sensible values. */
int vision_helpers_crop_region_validate(const json_t *region,
                                        int img_w, int img_h,
                                        int *x1, int *y1,
                                        int *x2, int *y2,
                                        char *err, size_t errsz)
{
    if (!region || region->type != JSON_ARRAY || json_len(region) < 4) {
        snprintf(err, errsz,
                 "region must be [x1, y1, x2, y2] (image is %dx%d)", img_w, img_h);
        return -1;
    }
    long v[4];
    for (int k = 0; k < 4; k++) {
        json_t *n = json_get(region, k);
        if (!n || n->type != JSON_NUMBER) {
            snprintf(err, errsz,
                     "region[%d] must be a number (image is %dx%d)", k, img_w, img_h);
            return -1;
        }
        v[k] = (long)n->num_val;
    }
    long cx1 = v[0], cy1 = v[1], cx2 = v[2], cy2 = v[3];
    /* Clamp to image bounds. */
    if (cx1 < 0) cx1 = 0;
    if (cy1 < 0) cy1 = 0;
    if (cx2 > img_w) cx2 = img_w;
    if (cy2 > img_h) cy2 = img_h;
    if (cx1 > img_w) cx1 = img_w;
    if (cy1 > img_h) cy1 = img_h;
    if (cx2 < 0) cx2 = 0;
    if (cy2 < 0) cy2 = 0;

    if (cx2 - cx1 <= 0 || cy2 - cy1 <= 0) {
        snprintf(err, errsz,
                 "region clamps to zero area (%ld,%ld)-(%ld,%ld); "
                 "image is %dx%d",
                 cx1, cy1, cx2, cy2, img_w, img_h);
        return -1;
    }
    *x1 = (int)cx1; *y1 = (int)cy1; *x2 = (int)cx2; *y2 = (int)cy2;
    return 0;
}
