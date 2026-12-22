/*
 * port_clipboard_helpers.c — C port of slermes_cli/clipboard.py
 *
 * Cross-platform clipboard access: macOS (osascript), Windows (PowerShell),
 * Linux (xclip), WSL (powershell.exe bridging), Wayland (wl-paste).
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/stat.h>

#include "slermes_json.h"
#include "slermes_logger.h"
#include "cli_slermes_cli.h"
extern void slermes_temp_dir(char *buf, size_t sz);
static const char *slermes_tmp_fallback(void) { static char buf[1024]; slermes_temp_dir(buf, sizeof buf); return buf; }

/* ── Named constants (single source; values mirror LIVE clipboard.py) ── */
#define CLIP_T_PROBE_S        3    /* _probe timeout=3 (xclip/wl-paste/convert legs) */
#define CLIP_T_PIPE_S         5    /* _pipe_to_file timeout=5 */
#define CLIP_T_PS_PROBE_S     5    /* _get_ps_exe probe timeout=5 */
#define CLIP_T_PS_CHECK_S     5    /* _windows_has_image timeout=5 */
#define CLIP_T_WSL_CHECK_S    8    /* _wsl_has_image timeout=8 */
#define CLIP_T_PS_EXTRACT_S   15   /* _windows_save/_wsl_save timeout=15 */
#define CLIP_T_OSASCRIPT_S    3    /* _osascript/_macos_pngpaste timeout=3 */
#define CLIP_PATH_BUF         1024 /* scratch path buffers (tmp/perf paths) */
#define CLIP_VERSION_BUF      4096 /* /proc/version read buffer */
#define CLIP_CAPTURE_INIT     1024 /* POSIX capture grow-from size */
#define CLIP_READ_CHUNK       1024 /* POSIX capture read chunk */
/* default image path derives from the temp dir at the use site (slermes_tmp_fallback) */
#define CLIP_EXE_XCLIP        "xclip"
#define CLIP_EXE_WL_PASTE     "wl-paste"
#define CLIP_EXE_POWERSHELL   "powershell"
#define CLIP_EXE_PWSH         "pwsh"
#define CLIP_EXE_POWERSHELL_EXE "powershell.exe"
#define CLIP_PS_MNT_PATH      "/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe"

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);
static int clip_run_to_file(char *const argv[], FILE *dest);
static int clip_run_stdin(char *const argv[], const char *data, size_t len,
                          int timeout_secs);
bool clipboard_is_png_file(const char *path);
bool clipboard_convert_to_png(const char *path);
bool clipboard_windows_save(const char *out_path);
bool clipboard_linux_save(const char *out_path);
static int ps_b64_decode_strict(const char *s, size_t len,
                                unsigned char **out, size_t *outlen);

/* Capture helper preserving the old run_cmd_capture contract: malloc'd
 * stdout with trailing CR/LF stripped, or NULL on spawn failure, empty
 * output, or nonzero exit when check_rc is set by caller via clip_run_capture. */
static char *clip_capture_str(char *const argv[], int timeout_secs) {
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, timeout_secs, &n, &rc);
    if (!out) return NULL;
    while (n > 0 && (out[n - 1] == 10 || out[n - 1] == 13)) out[--n] = 0;
    if (n == 0) { free(out); return NULL; }
    return out;
}

/* ── macOS ───────────────────────────────────────────────────── */
/* ── macOS ─────────────────────────────────────────────────────
 * Unconditional argv implementations (no shell, no platform gate):
 * off-macOS the tools simply do not exist and spawns fail cleanly,
 * which is exactly how LIVE behaves -- _macos_* are only reached via
 * the darwin branch of save_clipboard_image/has_clipboard_image. */
/* PoP: clipboard_macos_save @ slermes_cli/clipboard.py:_macos_save */
int clipboard_macos_save(const char *text) {
    if (!text) return -1;
    char *argv[] = {"pbcopy", NULL};
    return clip_run_stdin(argv, text, strlen(text), CLIP_T_PIPE_S) == 0 ? 0 : -1;
}
/* PoP: clipboard_macos_pngpaste @ slermes_cli/clipboard.py:_macos_pngpaste */
char *clipboard_macos_pngpaste(const char *out_path) {
    static char defbuf[1024];
    const char *dest = out_path ? out_path : (snprintf(defbuf, sizeof(defbuf), "%s/clip.png", slermes_tmp_fallback()), defbuf);
    char *argv[] = {"pngpaste", (char *)dest, NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, CLIP_T_OSASCRIPT_S, &n, &rc);
    free(out);
    /* LIVE: rc==0 and dest non-empty; NULL otherwise (was unconditional). */
    struct stat st;
    if (rc != 0 || stat(dest, &st) != 0 || st.st_size == 0) return NULL;
    return strdup(dest);
}
/* PoP: clipboard_macos_osascript @ slermes_cli/clipboard.py:_macos_osascript */
char *clipboard_macos_osascript(const char *script) {
    /* LIVE _osascript: stdout verbatim on rc==0, "" on any failure. */
    if (!script) return strdup("");
    char *argv[] = {"osascript", "-e", (char *)script, NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, CLIP_T_OSASCRIPT_S, &n, &rc);
    if (!out || rc != 0) { free(out); return strdup(""); }
    return out;
}
/* ── macOS image save legs (LIVE _macos_osascript/_macos_save_file_image) ──
 * Written cross-platform (argv tools only, no shell): they run under
 * fake osascript/pngpaste in gates and under the real tools on macOS.
 * The clipboard-info probe decides bitmap vs Finder file-url. */
static const char *const CLIP_PNGF_MARK = "\xC2\xAB" "class PNGf" "\xC2\xBB";
static const char *const CLIP_TIFF_MARK = "\xC2\xAB" "class TIFF" "\xC2\xBB";
static const char *const CLIP_FURL_MARK = "\xC2\xAB" "class furl" "\xC2\xBB";

static bool macos_has_bitmap(const char *info) {
    return info && (strstr(info, CLIP_PNGF_MARK) || strstr(info, CLIP_TIFF_MARK));
}

static bool macos_is_image_ext(const char *path) {
    static const char *const exts[] = {".png", ".jpg", ".jpeg", ".gif", ".webp", ".bmp", ".tiff", ".tif"};
    const char *dot = strrchr(path, '.');
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    if (!dot || (slash && dot < slash) || (bslash && dot < bslash)) return false;
    size_t i;
    for (i = 0; i < sizeof(exts) / sizeof(exts[0]); i++) {
        const char *e = exts[i];
        size_t j = 0;
        int eq = 1;
        while (e[j]) {
            char c = dot[j];
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            if (c != e[j]) { eq = 0; break; }
            j++;
        }
        if (eq && dot[j] == '\0') return true;
    }
    return false;
}

/* LIVE _macos_clipboard_file_image: malloc'd path or NULL. */
static char *macos_clipboard_file_image(void) {
    char *expr = "POSIX path of (the clipboard as " "\xC2\xAB" "class furl" "\xC2\xBB" ")";
    char *argv[] = {"osascript", "-e", expr, NULL};
    char *raw = clip_capture_str(argv, CLIP_T_OSASCRIPT_S);
    if (!raw) return NULL;
    /* Path() of the stripped stdout; suffix + isfile gate it. */
    char *path = raw;
    struct stat st;
    if (!macos_is_image_ext(path) || stat(path, &st) != 0) {
        free(raw);
        return NULL;
    }
    return path;
}

static bool macos_save_file_image(const char *dest) {
    char *src = macos_clipboard_file_image();
    if (!src) return false;
    FILE *in = fopen(src, "rb");
    FILE *out = in ? fopen(dest, "wb") : NULL;
    free(src);
    if (!in || !out) {
        if (in) fclose(in);
        remove(dest);
        return false;
    }
    char buf[8192];
    size_t rd;
    int bad = 0;
    while ((rd = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, rd, out) != rd) { bad = 1; break; }
    }
    fclose(in);
    if (fclose(out) != 0) bad = 1;
    if (!bad && (clipboard_is_png_file(dest) ||
                 (clipboard_convert_to_png(dest) && clipboard_is_png_file(dest)))) {
        return true;
    }
    remove(dest);
    return false;
}

/* LIVE _macos_osascript(dest) save leg. */
static bool macos_osascript_save(const char *dest) {
    char *info_argv[] = {"osascript", "-e", "clipboard info", NULL};
    char *info = clip_capture_str(info_argv, CLIP_T_OSASCRIPT_S);
    if (!macos_has_bitmap(info)) {
        bool has_furl = info && strstr(info, CLIP_FURL_MARK) != NULL;
        free(info);
        return has_furl && macos_save_file_image(dest);
    }
    free(info);
    char script[2048];
    snprintf(script, sizeof(script),
        "try\n"
        "  set imgData to the clipboard as " "\xC2\xAB" "class PNGf" "\xC2\xBB" "\n"
        "  set f to open for access POSIX file \"%s\" with write permission\n"
        "  write imgData to f\n"
        "  close access f\n"
        "on error\n"
        "  return \"fail\"\n"
        "end try\n", dest);
    char *argv[] = {"osascript", "-e", script, NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, CLIP_T_PIPE_S, &n, &rc);
    bool ok = out && rc == 0 && strstr(out, "fail") == NULL;
    free(out);
    struct stat st;
    return ok && stat(dest, &st) == 0 && st.st_size > 0;
}

/* PoP: clipboard_save_clipboard_image @ slermes_cli/clipboard.py:save_clipboard_image
 * Platform dispatcher (LIVE): darwin pngpaste||osascript, win32 windows,
 * else linux backends. CLIP_WC_PLATFORM override is the gate hook
 * mirroring the twin's sys.platform patch. */
bool clipboard_save_clipboard_image(const char *dest) {
    if (!dest) return false;
    const char *platform = getenv("CLIP_WC_PLATFORM");
    if (!platform || !*platform) {
#if defined(__APPLE__)
        platform = "darwin";
#elif defined(_WIN32)
        platform = "win32";
#else
        platform = "linux";
#endif
    }
    if (strcmp(platform, "darwin") == 0) {
        return clipboard_macos_pngpaste(dest) != NULL || macos_osascript_save(dest);
    }
    if (strcmp(platform, "win32") == 0) {
        return clipboard_windows_save(dest);
    }
    return clipboard_linux_save(dest);
}

/* PoP: clipboard_macos_has_image @ slermes_cli/clipboard.py:_macos_has_image */
bool clipboard_macos_has_image(void) {
    char *info_argv[] = {"osascript", "-e", "clipboard info", NULL};
    char *info = clip_capture_str(info_argv, CLIP_T_OSASCRIPT_S);
    if (macos_has_bitmap(info)) { free(info); return true; }
    bool has_furl = info && strstr(info, CLIP_FURL_MARK) != NULL;
    free(info);
    if (!has_furl) return false;
    char *f = macos_clipboard_file_image();
    free(f);
    return f != NULL;
}

/* ── Windows / PowerShell ──────────────────────────────────────── */
/* PoP: clipboard_run_powershell @ slermes_cli/clipboard.py:_run_powershell */
char *clipboard_run_powershell(const char *script) {
    if (!script) return NULL;
    char *argv[] = {CLIP_EXE_POWERSHELL_EXE, "-NoProfile", "-NonInteractive", "-Command", (char *)script, NULL};
    return clip_capture_str(argv, CLIP_T_PS_PROBE_S);
}

/* PoP: clipboard_write_base64_image @ slermes_cli/clipboard.py:_write_base64_image */
bool clipboard_write_base64_image(const char *b64, const char *out_path) {
    if (!b64 || !out_path) return false;
    /* in-process strict decode (was: echo|base64 shell pipeline) */
    size_t len = strlen(b64);
    while (len > 0 && (b64[len - 1] == 32 || b64[len - 1] == 9 || b64[len - 1] == 10 || b64[len - 1] == 13)) len--;
    size_t head = 0;
    while (head < len && (b64[head] == 32 || b64[head] == 9 || b64[head] == 10 || b64[head] == 13)) head++;
    unsigned char *dec = NULL;
    size_t dlen = 0;
    if (ps_b64_decode_strict(b64 + head, len - head, &dec, &dlen) != 0) return false;
    FILE *f = fopen(out_path, "wb");
    if (!f) { free(dec); return false; }
    size_t wr = dlen ? fwrite(dec, 1, dlen, f) : 0;
    int crc = fclose(f);
    free(dec);
    return crc == 0 && wr == dlen;
}

/* PoP: clipboard_powershell_has_image @ slermes_cli/clipboard.py:_powershell_has_image */
bool clipboard_powershell_has_image(void) {
    char *r = clipboard_run_powershell("Get-Clipboard -Format Image 2>$null | Select-Object -First 1");
    bool found = r && r[0];
    free(r);
    return found;
}

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);

/* ── PowerShell clipboard extraction (LIVE _ps_clipboard, dest leg) ──
 * The three extract scripts are byte-identical to LIVE
 * _PS_IMAGE_STRATEGIES, in order. Each prints base64 PNG on stdout;
 * LIVE strict-decodes (validate=True), writes dest, and requires a
 * non-empty file. A missing executable ends the whole chain; every
 * other failure unlinks any partial dest and tries the next strategy. */
static const char *const PS_EXTRACT_SCRIPTS[] = {
/* strategy 1 */
    "Add-Type -AssemblyName System.Windows.Forms;Add-Type -AssemblyName System.Drawing;$img = [System.Windows.Forms.Clipboard]::GetImage();if ($null -eq $img) { exit 1 }$ms = New-Object System.IO.MemoryStream;$img.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png);[System.Convert]::ToBase64String($ms.ToArray())",
    /* strategy 2 */
    "try { Add-Type -AssemblyName System.Drawing;Add-Type -AssemblyName PresentationCore;Add-Type -AssemblyName WindowsBase;$img = Get-Clipboard -Format Image -ErrorAction Stop;if ($null -eq $img) { exit 1 }$ms = New-Object System.IO.MemoryStream;if ($img -is [System.Drawing.Image]) {$img.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)} elseif ($img -is [System.Windows.Media.Imaging.BitmapSource]) {$enc = New-Object System.Windows.Media.Imaging.PngBitmapEncoder;$enc.Frames.Add([System.Windows.Media.Imaging.BitmapFrame]::Create($img));$enc.Save($ms)} else { exit 2 }[System.Convert]::ToBase64String($ms.ToArray())} catch { exit 1 }",
    /* strategy 3 */
    "try { $files = Get-Clipboard -Format FileDropList -ErrorAction Stop;$exts = @('.bmp','.gif','.jpeg','.jpg','.png','.tif','.tiff','.webp');$hit = $files | Where-Object { $exts -contains ([System.IO.Path]::GetExtension($_).ToLowerInvariant()) } | Select-Object -First 1;if ($null -eq $hit) { exit 1 }[System.Convert]::ToBase64String([System.IO.File]::ReadAllBytes($hit))} catch { exit 1 }",};

/* Check legs (dest==None): rc==0 and "True" in stdout, in order. */
static const char *const PS_CHECK_SCRIPTS[] = {
/* check 1 */
    "Add-Type -AssemblyName System.Windows.Forms;[System.Windows.Forms.Clipboard]::ContainsImage()",
    /* check 2 */
    "try { $img = Get-Clipboard -Format Image -ErrorAction Stop;if ($null -ne $img) { 'True' } else { 'False' }} catch { 'False' }",
    /* check 3 */
    "try { $files = Get-Clipboard -Format FileDropList -ErrorAction Stop;$exts = @('.bmp','.gif','.jpeg','.jpg','.png','.tif','.tiff','.webp');$hit = $files | Where-Object { $exts -contains ([System.IO.Path]::GetExtension($_).ToLowerInvariant()) } | Select-Object -First 1;if ($null -ne $hit) { 'True' } else { 'False' }} catch { 'False' }",};

static bool ps_clipboard_check(const char *exe, int timeout_secs) {
    size_t si;
    for (si = 0; si < sizeof(PS_CHECK_SCRIPTS) / sizeof(PS_CHECK_SCRIPTS[0]); si++) {
        char *argv[] = {(char *)exe, "-NoProfile", "-NonInteractive", "-Command",
                        (char *)PS_CHECK_SCRIPTS[si], NULL};
        size_t n = 0;
        int rc = -1;
        char *out = clip_run_capture(argv, timeout_secs, &n, &rc);
        if (!out) return false;
        bool hit = rc == 0 && strstr(out, "True") != NULL;
        free(out);
        if (hit) return true;
    }
    return false;
}

static int ps_b64_val(int c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

/* Strict decode mirroring base64.b64decode(s, validate=True): length a
 * multiple of 4, '=' padding only as the final one or two chars. */
static int ps_b64_decode_strict(const char *s, size_t len,
                                unsigned char **out, size_t *outlen) {
    if (len == 0 || len % 4 != 0) return -1;
    size_t pad = 0;
    if (s[len - 1] == '=') pad++;
    if (len > 1 && s[len - 2] == '=') pad++;
    size_t i;
    for (i = 0; i + pad < len; i++) {
        if (ps_b64_val((unsigned char)s[i]) < 0) return -1;
    }
    size_t olen = (len / 4) * 3 - pad;
    unsigned char *buf = malloc(olen ? olen : 1);
    if (!buf) return -1;
    size_t o = 0;
    for (i = 0; i < len; i += 4) {
        int a = ps_b64_val((unsigned char)s[i]);
        int b = ps_b64_val((unsigned char)s[i + 1]);
        int c = s[i + 2] == '=' ? 0 : ps_b64_val((unsigned char)s[i + 2]);
        int d = s[i + 3] == '=' ? 0 : ps_b64_val((unsigned char)s[i + 3]);
        if (a < 0 || b < 0 || c < 0 || d < 0) { free(buf); return -1; }
        if (o < olen) buf[o++] = (unsigned char)((a << 2) | (b >> 4));
        if (o < olen) buf[o++] = (unsigned char)(((b & 15) << 4) | (c >> 2));
        if (o < olen) buf[o++] = (unsigned char)(((c & 3) << 6) | d);
    }
    *out = buf;
    *outlen = olen;
    return 0;
}

static bool ps_dest_nonempty(const char *path) {
    struct stat st;
    return path && stat(path, &st) == 0 && st.st_size > 0;
}

/* Returns false immediately only when the executable cannot be spawned
 * (LIVE FileNotFoundError ends the chain); timeouts and decode/write
 * failures unlink dest and fall through to the next strategy. */
static bool ps_clipboard_extract(const char *exe, const char *dest) {
    size_t si;
    for (si = 0; si < sizeof(PS_EXTRACT_SCRIPTS) / sizeof(PS_EXTRACT_SCRIPTS[0]); si++) {
        char *argv[] = {(char *)exe, "-NoProfile", "-NonInteractive", "-Command",
                        (char *)PS_EXTRACT_SCRIPTS[si], NULL};
        size_t n = 0;
        int rc = -1;
        char *out = clip_run_capture(argv, CLIP_T_PS_EXTRACT_S, &n, &rc);
        if (!out) return false;
        if (rc == -2) {
            free(out);
            remove(dest);
            continue;
        }
        bool done = false;
        if (rc == 0) {
            size_t b = 0, e = n;
            while (b < e && (out[b] == ' ' || out[b] == '\t' || out[b] == '\n' || out[b] == '\r')) b++;
            while (e > b && (out[e - 1] == ' ' || out[e - 1] == '\t' || out[e - 1] == '\n' || out[e - 1] == '\r')) e--;
            if (b < e) {
                unsigned char *dec = NULL;
                size_t dlen = 0;
                if (ps_b64_decode_strict(out + b, e - b, &dec, &dlen) != 0) {
                    remove(dest);
                } else {
                    FILE *f = fopen(dest, "wb");
                    if (!f) {
                        free(dec);
                        remove(dest);
                    } else {
                        if (dlen > 0) { size_t wr = fwrite(dec, 1, dlen, f); (void)wr; }
                        fclose(f);
                        free(dec);
                        if (ps_dest_nonempty(dest)) done = true;
                    }
                }
            }
        }
        free(out);
        if (done) return true;
    }
    return false;
}

static int ps_exe_cache = -1; /* -1 unknown, 0 none, 1 powershell, 2 pwsh */

/* Test/gate hook mirroring a twin resetting LIVE's module-level _ps_exe
 * cache between fixtures. */
void clipboard_reset_ps_exe_cache(void) { ps_exe_cache = -1; }

/* PoP: clipboard_powershell_save_image @ slermes_cli/clipboard.py:_powershell_save_image
 * Kept for link compatibility with older gates; the real contract lives
 * in clipboard_windows_save/_wsl_save (bool). Returns the path on
 * success, NULL otherwise (never an unconditional strdup). */
char *clipboard_powershell_save_image(const char *out_path) {
    if (!out_path) return NULL;
    return ps_clipboard_extract(CLIP_EXE_POWERSHELL, out_path) ? strdup(out_path) : NULL;
}

/* PoP: clipboard_find_powershell @ slermes_cli/clipboard.py:_find_powershell */
const char *clipboard_find_powershell(void) {
    const char *candidates[] = {CLIP_PS_MNT_PATH, CLIP_EXE_POWERSHELL_EXE};
    for (int i = 0; i < 2; i++) {
        if (access(candidates[i], X_OK) == 0) return candidates[i];
    }
    return CLIP_EXE_POWERSHELL_EXE;
}

/* PoP: clipboard_get_ps_exe @ slermes_cli/clipboard.py:_get_ps_exe
 * First of powershell/pwsh whose `echo ok` probe exits 0 printing ok;
 * cached per process exactly like LIVE's module-level _ps_exe. */
const char *clipboard_get_ps_exe(void) {
    if (ps_exe_cache < 0) {
        static const char *names[] = {CLIP_EXE_POWERSHELL, CLIP_EXE_PWSH};
        ps_exe_cache = 0;
        size_t i;
        for (i = 0; i < 2; i++) {
            char *argv[] = {(char *)names[i], "-NoProfile", "-NonInteractive", "-Command", "echo ok", NULL};
            size_t n = 0;
            int rc = -1;
            char *out = clip_run_capture(argv, CLIP_T_PS_PROBE_S, &n, &rc);
            bool ok = out && rc == 0 && strstr(out, "ok") != NULL;
            free(out);
            if (ok) { ps_exe_cache = (int)i + 1; break; }
        }
    }
    return ps_exe_cache == 1 ? CLIP_EXE_POWERSHELL : ps_exe_cache == 2 ? CLIP_EXE_PWSH : NULL;
}

/* PoP: clipboard_windows_has_image @ slermes_cli/clipboard.py:_windows_has_image */
bool clipboard_windows_has_image(void) {
    const char *ps = clipboard_get_ps_exe();
    return ps && ps_clipboard_check(ps, CLIP_T_PS_CHECK_S);
}

/* PoP: clipboard_windows_save @ slermes_cli/clipboard.py:_windows_save */
bool clipboard_windows_save(const char *out_path) {
    if (!out_path) return false;
    const char *ps = clipboard_get_ps_exe();
    if (!ps) return false;
    return ps_clipboard_extract(ps, out_path);
}

/* ── Linux ───────────────────────────────────────────────────── */
bool clipboard_wsl_save(const char *out_path);
bool clipboard_wayland_save(const char *out_path);
bool clipboard_xclip_save(const char *out_path);

/* Gate hook mirroring a twin patching LIVE's _is_wsl: -1 auto, 0/1 forced. */
static int clip_wsl_override = -1;
void clipboard_linux_set_wsl_override(int v) { clip_wsl_override = v; }

/* LIVE is_wsl: "microsoft" in /proc/version, case-insensitive, cached. */
static bool clip_is_wsl(void) {
    if (clip_wsl_override >= 0) return clip_wsl_override != 0;
    static int cached = -1;
    if (cached < 0) {
        cached = 0;
        FILE *f = fopen("/proc/version", "r");
        if (f) {
            char buf[CLIP_VERSION_BUF];
            size_t n = fread(buf, 1, sizeof(buf) - 1, f);
            fclose(f);
            buf[n] = 0;
            size_t i;
            for (i = 0; buf[i]; i++) {
                if (buf[i] >= 'A' && buf[i] <= 'Z') buf[i] = (char)(buf[i] - 'A' + 'a');
            }
            if (strstr(buf, "microsoft") != NULL) cached = 1;
        }
    }
    return cached != 0;
}

/* PoP: clipboard_linux_save @ slermes_cli/clipboard.py:_linux_save
 * Dispatcher, not a text pipe: try each ENABLED backend's image save in
 * order (WSL via powershell.exe, Wayland when WAYLAND_DISPLAY is set,
 * X11 xclip always). The old PoP popped text into xclip's stdin and
 * returned pclose status -- a different function entirely. */
bool clipboard_linux_save(const char *out_path) {
    if (!out_path) return false;
    if (clip_is_wsl() && clipboard_wsl_save(out_path)) return true;
    const char *wd = getenv("WAYLAND_DISPLAY");
    if (wd && *wd && clipboard_wayland_save(out_path)) return true;
    return clipboard_xclip_save(out_path);
}

/* PoP: clipboard_wsl_has_image @ slermes_cli/clipboard.py:_wsl_has_image */
bool clipboard_wsl_has_image(void) { return ps_clipboard_check(CLIP_EXE_POWERSHELL_EXE, CLIP_T_WSL_CHECK_S); }

/* PoP: clipboard_wsl_save @ slermes_cli/clipboard.py:_wsl_save */
bool clipboard_wsl_save(const char *out_path) {
    if (!out_path) return false;
    return ps_clipboard_extract(CLIP_EXE_POWERSHELL_EXE, out_path);
}

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);

/* PoP: clipboard_wayland_has_image @ slermes_cli/clipboard.py:_wayland_has_image
 * LIVE: _probe(_WL_LIST_TYPES, 3, lambda r: r.returncode == 0 and any(
 * t.startswith("image/") for t in r.stdout.splitlines())). Any image type
 * counts -- not just image/png. The old PoP grepped for image/png
 * through `grep -q` (prints nothing, capture always NULL): constant
 * false, and wrong even if the grep had worked. */
bool clipboard_wayland_has_image(void) {
    char *list_argv[] = {CLIP_EXE_WL_PASTE, "--list-types", NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(list_argv, CLIP_T_PROBE_S, &n, &rc);
    bool ok = false;
    if (out && rc == 0) {
        const char *cur = out;
        while (*cur) {
            if (strncmp(cur, "image/", 6) == 0) { ok = true; break; }
            const char *eol = strchr(cur, '\n');
            if (!eol) break;
            cur = eol + 1;
        }
    }
    free(out);
    return ok;
}

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);
static int clip_run_to_file(char *const argv[], FILE *dest);
bool clipboard_convert_to_png(const char *path);
bool clipboard_is_png_file(const char *path);

/* _convert_to_png in-place leg (ImageMagick only; LIVE tries Pillow first,
 * then this exact rename/convert/restore dance, and finally returns
 * _nonempty(path) -- so a failed conversion of a non-empty file still
 * reports True here and the caller's _is_png_file check decides). */
static bool wl_path_nonempty(const char *path) {
    struct stat st;
    return path && stat(path, &st) == 0 && st.st_size > 0;
}

/* PoP: clipboard_convert_to_png @ slermes_cli/clipboard.py:_convert_to_png
 * In-place semantics like LIVE: rename path -> path.bmp, run
 * ["convert", tmp, "png:"+path], on failure rename back, and finally
 * return _nonempty(path) -- so a failed conversion of a non-empty file
 * still reports True (the caller's _is_png_file check decides). LIVE
 * tries Pillow first; on the payloads this port is exercised with
 * Pillow raises and both sides take this ImageMagick leg. */
bool clipboard_convert_to_png(const char *path) {
    if (!path) return false;
    char tmp[CLIP_PATH_BUF];
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    const char *seg = slash > bslash ? slash : bslash;
    const char *dot = strrchr(path, '.');
    size_t base;
    if (dot && (!seg || dot > seg)) base = (size_t)(dot - path);
    else base = strlen(path);
    if (base + 5 >= sizeof(tmp)) return wl_path_nonempty(path);
    memcpy(tmp, path, base);
    memcpy(tmp + base, ".bmp", 5);
    if (rename(path, tmp) != 0) return wl_path_nonempty(path);
    char png_out[CLIP_PATH_BUF];
    if (snprintf(png_out, sizeof(png_out), "png:%s", path) >= (int)sizeof(png_out)) {
        rename(tmp, path);
        return wl_path_nonempty(path);
    }
    char *argv[] = {"convert", tmp, png_out, NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, CLIP_T_PIPE_S, &n, &rc);
    free(out);
    if (rc == 0 && wl_path_nonempty(path)) {
        remove(tmp);
        return true;
    }
    rename(tmp, path);
    return wl_path_nonempty(path);
}

static bool wl_convert_in_place(const char *path) {
    return clipboard_convert_to_png(path);
}

/* PoP: clipboard_wayland_save @ slermes_cli/clipboard.py:_wayland_save
 * Contract (LIVE): list types first (rc!=0 means NO types, even if stdout
 * named image/png); pick the first preference-list mime present as an
 * exact line; stream `wl-paste --type <mime>` into dest. Any failure
 * after dest was opened unlinks it. Non-PNG payloads must convert to a
 * real PNG in place or dest is unlinked. The old PoP always shelled
 * `--type image/png`, ignored every exit status, and returned the path. */
bool clipboard_wayland_save(const char *out_path) {
    if (!out_path) return false;
    static char *list_argv[] = {CLIP_EXE_WL_PASTE, "--list-types", NULL};
    size_t n = 0;
    int rc = -1;
    char *types_out = clip_run_capture(list_argv, CLIP_T_PROBE_S, &n, &rc);
    if (!types_out) return false;
    const char *mime = NULL;
    if (rc == 0) {
        static const char *prefs[] = {"image/png", "image/jpeg", "image/bmp", "image/gif", "image/webp"};
        size_t pi;
        for (pi = 0; pi < sizeof(prefs) / sizeof(prefs[0]) && !mime; pi++) {
            size_t plen = strlen(prefs[pi]);
            const char *cur = types_out;
            while (*cur) {
                const char *eol = strchr(cur, '\n');
                size_t llen = eol ? (size_t)(eol - cur) : strlen(cur);
                if (llen > 0 && cur[llen - 1] == '\r') llen--;
                if (llen == plen && strncmp(cur, prefs[pi], plen) == 0) { mime = prefs[pi]; break; }
                if (!eol) break;
                cur = eol + 1;
            }
        }
    }
    free(types_out);
    if (!mime) return false;
    FILE *dest = fopen(out_path, "wb");
    if (!dest) return false;
    char *paste_argv[] = {CLIP_EXE_WL_PASTE, "--type", (char *)mime, NULL};
    int src = clip_run_to_file(paste_argv, dest);
    fclose(dest);
    if (src != 0 || !wl_path_nonempty(out_path)) {
        remove(out_path);
        return false;
    }
    if (strcmp(mime, "image/png") == 0) return true;
    if (wl_convert_in_place(out_path) && clipboard_is_png_file(out_path)) return true;
    remove(out_path);
    return false;
}



/* PoP: clipboard_is_png_file @ slermes_cli/clipboard.py:_is_png_file */
bool clipboard_is_png_file(const char *path) {
    if (!path) return false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char header[8];
    size_t rd = fread(header, 1, 8, f);
    fclose(f);
    if (rd < 8) return false;
    /* LIVE compares all 8 signature bytes (_PNG_SIGNATURE); checking only
     * the first 4 accepted any file starting with the PNG magic prefix. */
    static const unsigned char sig[8] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    return memcmp(header, sig, sizeof(sig)) == 0;
}

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);

/* PoP: clipboard_xclip_has_image @ slermes_cli/clipboard.py:_xclip_has_image
 * LIVE: _probe(TARGETS, 3, lambda r: r.returncode == 0 and "image/png" in
 * r.stdout) -- BOTH conditions. The old PoP piped through `grep -q`, which
 * prints nothing, so the capture was always NULL and this always returned
 * false (and leaked). */
bool clipboard_xclip_has_image(void) {
    char *probe_argv[] = {CLIP_EXE_XCLIP, "-selection", "clipboard", "-t", "TARGETS", "-o", NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(probe_argv, CLIP_T_PROBE_S, &n, &rc);
    bool ok = out && rc == 0 && strstr(out, "image/png") != NULL;
    free(out);
    return ok;
}

/* ── argv exec helpers (no shell) ────────────────────────────────
 * _xclip_save/_wayland_save/_ps_clipboard drive external programs by
 * argv. Spawning goes through the tree's platform seam
 * (slermes_spawn/slermes_wait in slermes_posix_compat.c -- CreateProcess
 * with proper quoting on Windows, fork+execvp elsewhere) so this file
 * does not grow a second spawn implementation. What stays local is the
 * stdio redirection LIVE's subprocess calls imply: stdin from the null
 * device, stdout captured (probe) or streamed into dest (save), with
 * LIVE's timeouts (3s probe / 5s pipe) enforced via slermes_wait. */
#include "slermes_posix_compat.h"

#ifndef _WIN32
#include <fcntl.h>
#include <time.h>
#endif

/* Run argv with stdin from the null device and stdout captured fully.
 * Returns a malloc'd NUL-terminated buffer (*out_len = byte count) and
 * *out_rc = exit code (-2 on timeout), or NULL when the program could
 * not be spawned at all (LIVE FileNotFoundError). */
static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc) {
    *out_len = 0;
    *out_rc = -1;
    int timeout_ms = (timeout_secs > 0 ? timeout_secs : CLIP_T_PROBE_S) * 1000;
#ifdef _WIN32
    FILE *tmp = tmpfile();
    if (!tmp) return NULL;
    fflush(stdout);
    int save_out = _dup(1);
    int save_in = _dup(0);
    FILE *nul = fopen("NUL", "rb");
    if (save_out < 0 || save_in < 0 || !nul) {
        if (save_out >= 0) _close(save_out);
        if (save_in >= 0) _close(save_in);
        if (nul) fclose(nul);
        fclose(tmp);
        return NULL;
    }
    _dup2(_fileno(tmp), 1);
    _dup2(_fileno(nul), 0);
    slermes_pid_t pid = slermes_spawn(argv);
    fflush(stdout);
    _dup2(save_out, 1);
    _dup2(save_in, 0);
    _close(save_out);
    _close(save_in);
    fclose(nul);
    if (pid == (slermes_pid_t)-1) { fclose(tmp); return NULL; }
    int status = -1;
    int wr = slermes_wait(pid, timeout_ms, &status);
    if (wr == SLERMES_WAIT_TIMEOUT) {
        slermes_kill(pid);
        slermes_wait(pid, -1, &status);
        *out_rc = -2;
    } else if (wr != SLERMES_WAIT_EXITED) {
        fclose(tmp);
        return NULL;
    } else {
        *out_rc = status;
    }
    long sz = ftell(tmp);
    if (sz < 0) sz = 0;
    fseek(tmp, 0, SEEK_SET);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(tmp); return NULL; }
    size_t rd = fread(buf, 1, (size_t)sz, tmp);
    buf[rd] = 0;
    *out_len = rd;
    fclose(tmp);
    return buf;
#else
    int fds[2];
    if (pipe(fds) != 0) return NULL;
    int devnull = open("/dev/null", O_RDONLY);
    int save_in = dup(0);
    int save_out = dup(1);
    if (save_in < 0 || save_out < 0) {
        if (save_in >= 0) close(save_in);
        if (save_out >= 0) close(save_out);
        if (devnull >= 0) close(devnull);
        close(fds[0]);
        close(fds[1]);
        return NULL;
    }
    if (devnull >= 0) dup2(devnull, 0);
    dup2(fds[1], 1);
    slermes_pid_t pid = slermes_spawn(argv);
    dup2(save_in, 0);
    dup2(save_out, 1);
    close(save_in);
    close(save_out);
    if (devnull >= 0) close(devnull);
    close(fds[1]);
    if (pid == (slermes_pid_t)-1) { close(fds[0]); return NULL; }
    int flags = fcntl(fds[0], F_GETFL, 0);
    if (flags >= 0) fcntl(fds[0], F_SETFL, flags | O_NONBLOCK);
    size_t cap = CLIP_CAPTURE_INIT, len = 0;
    char *buf = malloc(cap);
    if (!buf) { close(fds[0]); slermes_kill(pid); slermes_wait(pid, -1, NULL); return NULL; }
    time_t deadline = time(NULL) + (timeout_secs > 0 ? timeout_secs : CLIP_T_PROBE_S);
    int status = -1;
    int reaped = 0;
    while (1) {
        char chunk[CLIP_READ_CHUNK];
        ssize_t r = read(fds[0], chunk, sizeof(chunk));
        if (r > 0) {
            if (len + (size_t)r + 1 > cap) {
                cap = (len + (size_t)r + 1) * 2;
                char *nb = realloc(buf, cap);
                if (!nb) break;
                buf = nb;
            }
            memcpy(buf + len, chunk, (size_t)r);
            len += (size_t)r;
            continue;
        }
        int st = -1;
        if (slermes_wait(pid, 0, &st) == SLERMES_WAIT_EXITED) { status = st; reaped = 1; break; }
        if (time(NULL) >= deadline) {
            slermes_kill(pid);
            slermes_wait(pid, -1, &st);
            status = st;
            reaped = 1;
            *out_rc = -2;
            break;
        }
        struct timespec ts = {0, 10000000};
        nanosleep(&ts, NULL);
    }
    for (;;) {
        char chunk[CLIP_READ_CHUNK];
        ssize_t r = read(fds[0], chunk, sizeof(chunk));
        if (r <= 0) break;
        if (len + (size_t)r + 1 > cap) {
            cap = (len + (size_t)r + 1) * 2;
            char *nb = realloc(buf, cap);
            if (!nb) break;
            buf = nb;
        }
        memcpy(buf + len, chunk, (size_t)r);
        len += (size_t)r;
    }
    close(fds[0]);
    if (!reaped) slermes_wait(pid, -1, &status);
    if (*out_rc != -2) *out_rc = status;
    buf[len] = 0;
    *out_len = len;
    return buf;
#endif
}

/* Run argv with stdin from the null device and stdout redirected to the
 * already-open dest file, LIVE _pipe_to_file style (timeout=5).
 * Returns the exit code (-2 on timeout), or -1 if spawn failed. */
static int clip_run_to_file(char *const argv[], FILE *dest) {
    fflush(dest);
#ifdef _WIN32
    fflush(stdout);
    int save_out = _dup(1);
    int save_in = _dup(0);
    FILE *nul = fopen("NUL", "rb");
    if (save_out < 0 || save_in < 0 || !nul) {
        if (save_out >= 0) _close(save_out);
        if (save_in >= 0) _close(save_in);
        if (nul) fclose(nul);
        return -1;
    }
    _dup2(_fileno(dest), 1);
    _dup2(_fileno(nul), 0);
    slermes_pid_t pid = slermes_spawn(argv);
    fflush(stdout);
    _dup2(save_out, 1);
    _dup2(save_in, 0);
    _close(save_out);
    _close(save_in);
    fclose(nul);
    if (pid == (slermes_pid_t)-1) return -1;
    int status = -1;
    int wr = slermes_wait(pid, CLIP_T_PIPE_S * 1000, &status);
    if (wr == SLERMES_WAIT_TIMEOUT) {
        slermes_kill(pid);
        slermes_wait(pid, -1, &status);
        return -2;
    }
    return wr == SLERMES_WAIT_EXITED ? status : -1;
#else
    fflush(stdout);
    int devnull = open("/dev/null", O_RDONLY);
    int save_in = dup(0);
    int save_out = dup(1);
    if (save_in < 0 || save_out < 0) {
        if (save_in >= 0) close(save_in);
        if (save_out >= 0) close(save_out);
        if (devnull >= 0) close(devnull);
        return -1;
    }
    if (devnull >= 0) dup2(devnull, 0);
    dup2(fileno(dest), 1);
    slermes_pid_t pid = slermes_spawn(argv);
    dup2(save_in, 0);
    dup2(save_out, 1);
    close(save_in);
    close(save_out);
    if (devnull >= 0) close(devnull);
    if (pid == (slermes_pid_t)-1) return -1;
    int status = -1;
    int wr = slermes_wait(pid, CLIP_T_PIPE_S * 1000, &status);
    if (wr == SLERMES_WAIT_TIMEOUT) {
        slermes_kill(pid);
        slermes_wait(pid, -1, &status);
        return -2;
    }
    return wr == SLERMES_WAIT_EXITED ? status : -1;
#endif
}


#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

/* Run argv with stdin fed from data[len] (LIVE subprocess.run(input=...)),
 * stdout/stderr inherited. Returns exit code (-2 timeout), -1 spawn fail. */
static int clip_run_stdin(char *const argv[], const char *data, size_t len,
                          int timeout_secs) {
    int timeout_ms = (timeout_secs > 0 ? timeout_secs : CLIP_T_PROBE_S) * 1000;
#ifdef _WIN32
    int fds[2];
    if (_pipe(fds, CLIP_READ_CHUNK, O_BINARY) != 0) return -1;
    int save_in = _dup(0);
    if (save_in < 0) { _close(fds[0]); _close(fds[1]); return -1; }
    _dup2(fds[0], 0);
    slermes_pid_t pid = slermes_spawn(argv);
    _dup2(save_in, 0);
    _close(save_in);
    _close(fds[0]);
    if (pid == (slermes_pid_t)-1) { _close(fds[1]); return -1; }
    size_t off = 0;
    while (off < len) {
        int w = _write(fds[1], data + off, (unsigned int)(len - off));
        if (w <= 0) break;
        off += (size_t)w;
    }
    _close(fds[1]);
#else
    int fds[2];
    if (pipe(fds) != 0) return -1;
    int save_in = dup(0);
    if (save_in < 0) { close(fds[0]); close(fds[1]); return -1; }
    dup2(fds[0], 0);
    slermes_pid_t pid = slermes_spawn(argv);
    dup2(save_in, 0);
    close(save_in);
    close(fds[0]);
    if (pid == (slermes_pid_t)-1) { close(fds[1]); return -1; }
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fds[1], data + off, len - off);
        if (w <= 0) break;
        off += (size_t)w;
    }
    close(fds[1]);
#endif
    int status = -1;
    int wr = slermes_wait(pid, timeout_ms, &status);
    if (wr == SLERMES_WAIT_TIMEOUT) {
        slermes_kill(pid);
        slermes_wait(pid, -1, &status);
        return -2;
    }
    return wr == SLERMES_WAIT_EXITED ? status : -1;
}


/* PoP: clipboard_xclip_save @ slermes_cli/clipboard.py:_xclip_save
 * Contract (LIVE): probe TARGETS first -- a missing xclip or no image/png
 * target returns False and dest is never touched. Otherwise stream the
 * image/png payload into dest; any failure in that step unlinks dest and
 * returns False. Success requires a non-empty dest. Returns bool, not the
 * path: the old PoP shell form returned strdup(out_path) unconditionally
 * and never probed at all. */
bool clipboard_xclip_save(const char *out_path) {
    if (!out_path) return false;
    char *probe_argv[] = {CLIP_EXE_XCLIP, "-selection", "clipboard", "-t", "TARGETS", "-o", NULL};
    size_t n = 0;
    int rc = -1;
    char *probe_out = clip_run_capture(probe_argv, CLIP_T_PROBE_S, &n, &rc);
    /* _xclip_save's probe ok() checks stdout only -- the exit code is
     * deliberately ignored here (unlike _xclip_has_image). */
    bool has_png = probe_out && strstr(probe_out, "image/png") != NULL;
    free(probe_out);
    if (!has_png) return false;
    FILE *dest = fopen(out_path, "wb");
    if (!dest) return false;
    char *save_argv[] = {CLIP_EXE_XCLIP, "-selection", "clipboard", "-t", "image/png", "-o", NULL};
    int src = clip_run_to_file(save_argv, dest);
    fclose(dest);
    if (src != 0) {
        remove(out_path);
        return false;
    }
    struct stat st;
    return stat(out_path, &st) == 0 && st.st_size > 0;
}

/* PoP: clipboard_has_clipboard_image @ slermes_cli/clipboard.py:has_clipboard_image
 * LIVE dispatcher: darwin -> _macos_has_image, win32 -> _windows_has_image,
 * else any(enabled and has()) over WSL/Wayland/X11 backends. The
 * CLIP_WC_PLATFORM override is the gate hook (twin patches sys.platform). */
bool clipboard_has_clipboard_image(void) {
    const char *platform = getenv("CLIP_WC_PLATFORM");
    if (!platform || !*platform) {
#if defined(__APPLE__)
        platform = "darwin";
#elif defined(_WIN32)
        platform = "win32";
#else
        platform = "linux";
#endif
    }
    if (strcmp(platform, "darwin") == 0) {
        return clipboard_macos_has_image();
    }
    if (strcmp(platform, "win32") == 0) {
        return clipboard_windows_has_image();
    }
    if (clip_is_wsl() && clipboard_wsl_has_image()) return true;
    const char *wd = getenv("WAYLAND_DISPLAY");
    if (wd && *wd && clipboard_wayland_has_image()) return true;
    return clipboard_xclip_has_image();
}

/* PoP: try_attach_clipboard_image @ cli.py:SlermesCLI.try_attach_clipboard_image
 * (declared in cli_gaps2_2026_08_26.h; no body existed -- seam callers in
 * cli_tui_mixin_flow.c dispatch to this by name "self._try_attach_clipboard_image"
 * is the mixin spelling). LIVE: counter+=1, save to
 * <home>/images/clip_<ts>_<counter>.png, append on success else counter-=1. */
bool try_attach_clipboard_image(hcli_t *self) {
    if (!self) return false;
    self->image_counter += 1;
    char ts[32];
    time_t now = time(NULL);
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", &tmv);
    extern void slermes_get_home(char *, size_t);
    char home[1024];
    slermes_get_home(home, sizeof(home));
    char img_path[1024];
    snprintf(img_path, sizeof(img_path), "%s/images/clip_%s_%d.png", home, ts, self->image_counter);
    /* LIVE: <home> joins with the platform separator; keep '%' joins
     * above POSIX-style (Windows APIs accept it) to match the twin. */
    if (clipboard_save_clipboard_image(img_path)) {
        char *copy = strdup(img_path);
        if (!copy) { self->image_counter -= 1; return false; }
        char **grown = realloc(self->attached_images, (self->attached_images_len + 1) * sizeof(char *));
        if (!grown) { free(copy); self->image_counter -= 1; return false; }
        self->attached_images = grown;
        self->attached_images[self->attached_images_len++] = copy;
        return true;
    }
    self->image_counter -= 1;
    return false;
}
