/*
 * port_clipboard_helpers.c — C port of hermes_cli/clipboard.py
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

#include "hermes_json.h"
#include "hermes_logger.h"

/* ── Shell helper ────────────────────────────────────────────── */
static char *run_cmd_capture(const char *cmd) {
    FILE *fp = popen(cmd, "r");
    if (!fp) return NULL;
    char buf[8192] = {0};
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    pclose(fp);
    if (n == 0) return NULL;
    /* strip trailing newlines */
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';
    return strdup(buf);
}

static int run_cmd_silent(const char *cmd) {
    return system(cmd);
}

/* ── macOS ───────────────────────────────────────────────────── */
#if defined(__APPLE__)
/* PoP: clipboard_macos_save @ hermes_cli/clipboard.py:_macos_save */
/* PoP: clipboard_macos_save @ hermes_cli/clipboard.py:_macos_save */
int clipboard_macos_save(const char *text) {
    if (!text) return -1;
    FILE *fp = popen("pbcopy", "w");
    if (!fp) return -1;
    fputs(text, fp);
    return pclose(fp);
}
/* PoP: clipboard_macos_has_image @ hermes_cli/clipboard.py:_macos_has_image */
bool clipboard_macos_has_image(void) {
    char *r = run_cmd_capture("osascript -e 'tell application \"System Events\" to get the clipboard' 2>/dev/null | grep -q 'TIFF\\|PNG\\|JPEG'");
    return r != NULL;
}
/* PoP: clipboard_macos_pngpaste @ hermes_cli/clipboard.py:_macos_pngpaste */
char *clipboard_macos_pngpaste(const char *out_path) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "pngpaste %s 2>/dev/null", out_path ? out_path : "/tmp/clip.png");
    run_cmd_silent(cmd);
    return strdup(out_path ? out_path : "/tmp/clip.png");
}
/* PoP: clipboard_macos_osascript @ hermes_cli/clipboard.py:_macos_osascript */
char *clipboard_macos_osascript(const char *script) {
    if (!script) return NULL;
    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "osascript -e '%s' 2>/dev/null", script);
    return run_cmd_capture(cmd);
}
#else
/* PoP: clipboard_macos_save @ hermes_cli/clipboard.py:_macos_save */
int clipboard_macos_save(const char *text) {
    /* macOS-only (pbcopy/pngpaste); on other platforms report unavailable. */
    (void)text;
    printf("macos clipboard unavailable\n");
    return -1;
}
/* PoP: clipboard_macos_has_image @ hermes_cli/clipboard.py:_macos_has_image */
bool clipboard_macos_has_image(void) {
    printf("macos clipboard unavailable\n");
    return false;
}
/* PoP: clipboard_macos_pngpaste @ hermes_cli/clipboard.py:_macos_pngpaste */
char *clipboard_macos_pngpaste(const char *out_path) {
    (void)out_path;
    printf("macos clipboard unavailable\n");
    return NULL;
}
/* PoP: clipboard_macos_osascript @ hermes_cli/clipboard.py:_macos_osascript */
char *clipboard_macos_osascript(const char *script) {
    (void)script;
    printf("macos clipboard unavailable\n");
    return NULL;
}
#endif

/* ── Windows / PowerShell ──────────────────────────────────────── */
/* PoP: clipboard_run_powershell @ hermes_cli/clipboard.py:_run_powershell */
char *clipboard_run_powershell(const char *script) {
    if (!script) return NULL;
    char cmd[8192];
    snprintf(cmd, sizeof(cmd), "powershell.exe -NoProfile -Command \"%s\" 2>/dev/null", script);
    return run_cmd_capture(cmd);
}

/* PoP: clipboard_write_base64_image @ hermes_cli/clipboard.py:_write_base64_image */
bool clipboard_write_base64_image(const char *b64, const char *out_path) {
    if (!b64 || !out_path) return false;
    char cmd[16384];
    snprintf(cmd, sizeof(cmd), "echo '%s' | base64 -d > %s 2>/dev/null", b64, out_path);
    return run_cmd_silent(cmd) == 0;
}

/* PoP: clipboard_powershell_has_image @ hermes_cli/clipboard.py:_powershell_has_image */
bool clipboard_powershell_has_image(void) {
    char *r = clipboard_run_powershell("Get-Clipboard -Format Image 2>$null | Select-Object -First 1");
    bool found = r && r[0];
    free(r);
    return found;
}

/* PoP: clipboard_powershell_save_image @ hermes_cli/clipboard.py:_powershell_save_image */
char *clipboard_powershell_save_image(const char *out_path) {
    char script[1024];
    snprintf(script, sizeof(script), "Get-Clipboard -Format Image | ForEach-Object { $_.Save('%s', 'PNG') }", out_path ? out_path : "/tmp/clip.png");
    clipboard_run_powershell(script);
    return strdup(out_path ? out_path : "/tmp/clip.png");
}

/* PoP: clipboard_find_powershell @ hermes_cli/clipboard.py:_find_powershell */
const char *clipboard_find_powershell(void) {
    const char *candidates[] = {"/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe", "powershell.exe"};
    for (int i = 0; i < 2; i++) {
        if (access(candidates[i], X_OK) == 0) return candidates[i];
    }
    return "powershell.exe";
}

/* PoP: clipboard_get_ps_exe @ hermes_cli/clipboard.py:_get_ps_exe */
const char *clipboard_get_ps_exe(void) { return clipboard_find_powershell(); }

/* PoP: clipboard_windows_has_image @ hermes_cli/clipboard.py:_windows_has_image */
bool clipboard_windows_has_image(void) { return clipboard_powershell_has_image(); }

/* PoP: clipboard_windows_save @ hermes_cli/clipboard.py:_windows_save */
char *clipboard_windows_save(const char *out_path) { return clipboard_powershell_save_image(out_path); }

/* ── Linux ───────────────────────────────────────────────────── */
/* PoP: clipboard_linux_save @ hermes_cli/clipboard.py:_linux_save */
int clipboard_linux_save(const char *text) {
    if (!text) return -1;
    FILE *fp = popen("xclip -selection clipboard 2>/dev/null", "w");
    if (!fp) return -1;
    fputs(text, fp);
    return pclose(fp);
}

/* PoP: clipboard_wsl_has_image @ hermes_cli/clipboard.py:_wsl_has_image */
bool clipboard_wsl_has_image(void) { return clipboard_powershell_has_image(); }

/* PoP: clipboard_wsl_save @ hermes_cli/clipboard.py:_wsl_save */
char *clipboard_wsl_save(const char *out_path) { return clipboard_powershell_save_image(out_path); }

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);

/* PoP: clipboard_wayland_has_image @ hermes_cli/clipboard.py:_wayland_has_image
 * LIVE: _probe(_WL_LIST_TYPES, 3, lambda r: r.returncode == 0 and any(
 * t.startswith("image/") for t in r.stdout.splitlines())). Any image/*
 * type counts -- not just image/png. The old PoP grepped for image/png
 * through `grep -q` (prints nothing, capture always NULL): constant
 * false, and wrong even if the grep had worked. */
bool clipboard_wayland_has_image(void) {
    char *list_argv[] = {"wl-paste", "--list-types", NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(list_argv, 3, &n, &rc);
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
bool clipboard_convert_to_png(const char *in_path, const char *out_path);
bool clipboard_is_png_file(const char *path);

/* _convert_to_png in-place leg (ImageMagick only; LIVE tries Pillow first,
 * then this exact rename/convert/restore dance, and finally returns
 * _nonempty(path) -- so a failed conversion of a non-empty file still
 * reports True here and the caller's _is_png_file check decides). */
static bool wl_path_nonempty(const char *path) {
    struct stat st;
    return path && stat(path, &st) == 0 && st.st_size > 0;
}

static bool wl_convert_in_place(const char *path) {
    char tmp[1024];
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
    bool converted = clipboard_convert_to_png(tmp, path);
    if (converted && wl_path_nonempty(path)) {
        remove(tmp);
        return true;
    }
    rename(tmp, path);
    return wl_path_nonempty(path);
}

/* PoP: clipboard_wayland_save @ hermes_cli/clipboard.py:_wayland_save
 * Contract (LIVE): list types first (rc!=0 means NO types, even if stdout
 * named image/png); pick the first preference-list mime present as an
 * exact line; stream `wl-paste --type <mime>` into dest. Any failure
 * after dest was opened unlinks it. Non-PNG payloads must convert to a
 * real PNG in place or dest is unlinked. The old PoP always shelled
 * `--type image/png`, ignored every exit status, and returned the path. */
bool clipboard_wayland_save(const char *out_path) {
    if (!out_path) return false;
    static char *list_argv[] = {"wl-paste", "--list-types", NULL};
    size_t n = 0;
    int rc = -1;
    char *types_out = clip_run_capture(list_argv, 3, &n, &rc);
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
    char *paste_argv[] = {"wl-paste", "--type", (char *)mime, NULL};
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


/* PoP: clipboard_convert_to_png @ hermes_cli/clipboard.py:_convert_to_png
 * The ImageMagick leg argv is ["convert", in, "png:"+out] -- the old PoP
 * shell form omitted the png: coder-spec. */
bool clipboard_convert_to_png(const char *in_path, const char *out_path) {
    if (!in_path || !out_path) return false;
    char png_out[1024];
    if (snprintf(png_out, sizeof(png_out), "png:%s", out_path) >= (int)sizeof(png_out)) return false;
    char *argv[] = {"convert", (char *)in_path, png_out, NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(argv, 5, &n, &rc);
    free(out);
    return rc == 0;
}

/* PoP: clipboard_is_png_file @ hermes_cli/clipboard.py:_is_png_file */
bool clipboard_is_png_file(const char *path) {
    if (!path) return false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned char header[8];
    size_t rd = fread(header, 1, 8, f);
    fclose(f);
    if (rd < 8) return false;
    return header[0] == 0x89 && header[1] == 0x50 && header[2] == 0x4E && header[3] == 0x47;
}

static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc);

/* PoP: clipboard_xclip_has_image @ hermes_cli/clipboard.py:_xclip_has_image
 * LIVE: _probe(TARGETS, 3, lambda r: r.returncode == 0 and "image/png" in
 * r.stdout) -- BOTH conditions. The old PoP piped through `grep -q`, which
 * prints nothing, so the capture was always NULL and this always returned
 * false (and leaked). */
bool clipboard_xclip_has_image(void) {
    char *probe_argv[] = {"xclip", "-selection", "clipboard", "-t", "TARGETS", "-o", NULL};
    size_t n = 0;
    int rc = -1;
    char *out = clip_run_capture(probe_argv, 3, &n, &rc);
    bool ok = out && rc == 0 && strstr(out, "image/png") != NULL;
    free(out);
    return ok;
}

/* ── argv exec helpers (no shell) ────────────────────────────────
 * _xclip_save drives an external program by argv. A shell string would
 * break on destination paths containing spaces and cannot distinguish
 * "tool missing" from "tool failed". POSIX: fork/execvp with a deadline
 * (the Python timeout=). Windows: _spawnvp (PATH search) with the child's
 * stdio redirected via dup2; _P_WAIT cannot be killed on a deadline, so
 * the timeout is unenforced there. */
#ifdef _WIN32
#include <process.h>
#include <io.h>
#include <fcntl.h>
#include <windows.h>
#else
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#endif


#ifdef _WIN32
/* Resolve argv0 the way CreateProcess does for LIVE's subprocess.run:
 * current directory, System32, Windows directory, then PATH. System32
 * precedes PATH, which is why "convert" on Windows executes NTFS
 * convert.exe and never ImageMagick's -- a real behaviour difference
 * between _spawnvp's PATH-first search and LIVE that the port must not
 * paper over. CreateProcess step 1 (the calling process's directory) is
 * skipped: CPython's is the interpreter dir, the port binary's is its
 * install dir, and in a water-cup harness it is the build dir holding
 * the fake tools, which would let exe location decide outcomes. */
static int clip_resolve_win32(const char *argv0, char *out, size_t outsz) {
    char dir[4096];
    char cand[4096];
    int i;
    for (i = 0; i < 3; i++) {
        DWORD got;
        if (i == 0) got = GetCurrentDirectoryA(sizeof(dir), dir);
        else if (i == 1) got = GetSystemDirectoryA(dir, sizeof(dir));
        else got = GetWindowsDirectoryA(dir, sizeof(dir));
        if (got == 0 || got >= sizeof(dir)) continue;
        if (snprintf(cand, sizeof(cand), "%s\\%s.exe", dir, argv0) >= (int)sizeof(cand)) continue;
        if (access(cand, 0) == 0) {
            snprintf(out, outsz, "%s", cand);
            return 1;
        }
    }
    return 0;
}

static int clip_spawn_wait(char *const argv[]) {
    char resolved[4096];
    if (clip_resolve_win32(argv[0], resolved, sizeof(resolved))) {
        return _spawnv(_P_WAIT, resolved, (const char *const *)argv);
    }
    return _spawnvp(_P_WAIT, argv[0], (const char *const *)argv);
}
#endif

/* Run argv, capturing stdout fully (probe). Returns a malloc'd
 * NUL-terminated buffer (*out_len = byte count) and *out_rc = exit code,
 * or NULL when the program could not be spawned at all. */
static char *clip_run_capture(char *const argv[], int timeout_secs,
                              size_t *out_len, int *out_rc) {
    *out_len = 0;
    *out_rc = -1;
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
    int rc = clip_spawn_wait(argv);
    fflush(stdout);
    _dup2(save_out, 1);
    _dup2(save_in, 0);
    _close(save_out);
    _close(save_in);
    fclose(nul);
    if (rc < 0) { fclose(tmp); return NULL; }
    *out_rc = rc;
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
    pid_t pid = fork();
    if (pid < 0) { close(fds[0]); close(fds[1]); return NULL; }
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) { dup2(devnull, 0); close(devnull); }
        dup2(fds[1], 1);
        close(fds[0]);
        close(fds[1]);
        execvp(argv[0], argv);
        _exit(127);
    }
    close(fds[1]);
    int flags = fcntl(fds[0], F_GETFL, 0);
    if (flags >= 0) fcntl(fds[0], F_SETFL, flags | O_NONBLOCK);
    size_t cap = 1024, len = 0;
    char *buf = malloc(cap);
    if (!buf) { close(fds[0]); kill(pid, SIGKILL); waitpid(pid, NULL, 0); return NULL; }
    time_t deadline = time(NULL) + (timeout_secs > 0 ? timeout_secs : 3);
    int status = 0;
    int reaped = 0;
    while (1) {
        char chunk[1024];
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
        if (waitpid(pid, &status, WNOHANG) == pid) { reaped = 1; break; }
        if (time(NULL) >= deadline) { kill(pid, SIGKILL); waitpid(pid, &status, 0); reaped = 1; *out_rc = -2; break; }
        struct timespec ts = {0, 10000000};
        nanosleep(&ts, NULL);
    }
    /* drain anything left after reap */
    for (;;) {
        char chunk[1024];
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
    if (!reaped) waitpid(pid, &status, 0);
    if (*out_rc != -2) *out_rc = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    buf[len] = 0;
    *out_len = len;
    return buf;
#endif
}

/* Run argv with stdout redirected to the already-open dest file.
 * Returns the exit code, or -1 if the program could not be spawned. */
static int clip_run_to_file(char *const argv[], FILE *dest) {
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
    fflush(dest);
    _dup2(_fileno(dest), 1);
    _dup2(_fileno(nul), 0);
    int rc = clip_spawn_wait(argv);
    fflush(stdout);
    _dup2(save_out, 1);
    _dup2(save_in, 0);
    _close(save_out);
    _close(save_in);
    fclose(nul);
    return rc;
#else
    fflush(dest);
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0) { dup2(devnull, 0); close(devnull); }
        dup2(fileno(dest), 1);
        execvp(argv[0], argv);
        _exit(127);
    }
    int status = 0;
    time_t deadline = time(NULL) + 5; /* _pipe_to_file timeout=5 */
    while (waitpid(pid, &status, WNOHANG) == 0) {
        if (time(NULL) >= deadline) {
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
            return -2;
        }
        struct timespec ts = {0, 10000000};
        nanosleep(&ts, NULL);
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

/* PoP: clipboard_xclip_save @ hermes_cli/clipboard.py:_xclip_save
 * Contract (LIVE): probe TARGETS first -- a missing xclip or no image/png
 * target returns False and dest is never touched. Otherwise stream the
 * image/png payload into dest; any failure in that step unlinks dest and
 * returns False. Success requires a non-empty dest. Returns bool, not the
 * path: the old PoP shell form returned strdup(out_path) unconditionally
 * and never probed at all. */
bool clipboard_xclip_save(const char *out_path) {
    if (!out_path) return false;
    char *probe_argv[] = {"xclip", "-selection", "clipboard", "-t", "TARGETS", "-o", NULL};
    size_t n = 0;
    int rc = -1;
    char *probe_out = clip_run_capture(probe_argv, 3, &n, &rc);
    /* _xclip_save's probe ok() checks stdout only -- the exit code is
     * deliberately ignored here (unlike _xclip_has_image). */
    bool has_png = probe_out && strstr(probe_out, "image/png") != NULL;
    free(probe_out);
    if (!has_png) return false;
    FILE *dest = fopen(out_path, "wb");
    if (!dest) return false;
    char *save_argv[] = {"xclip", "-selection", "clipboard", "-t", "image/png", "-o", NULL};
    int src = clip_run_to_file(save_argv, dest);
    fclose(dest);
    if (src != 0) {
        remove(out_path);
        return false;
    }
    struct stat st;
    return stat(out_path, &st) == 0 && st.st_size > 0;
}
