/* gate: port__hermes_cli_clipboard_py__has_clipboard_image
 *
 * Dispatcher probe gate (was STUB_GATE over the gaps3 strdup("") stub).
 * Fixtures select platform + per-tool probe behaviour across fake
 * powershell/wl-paste/xclip/osascript on one PATH with one argv log.
 * darwin-furl-present materializes furl_src.jpg in the sandbox cwd.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#include <io.h>
#endif
#include "watercup.h"

#define GATE_WINLIBS_GCC "C:/winlibs/mingw64/bin/gcc.exe"
#define GATE_PATH_BUF 4096
#define GATE_LOG_BUF 8192

extern bool clipboard_has_clipboard_image(void);
extern void clipboard_linux_set_wsl_override(int v);
extern void clipboard_reset_ps_exe_cache(void);

static void set_env(const char *k, const char *v) {
#ifdef _WIN32
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

static void prepend_path(const char *dir) {
    const char *old = getenv("PATH");
    char buf[GATE_LOG_BUF];
    if (!dir || !*dir) return;
#ifdef _WIN32
    if (old && *old) snprintf(buf, sizeof(buf), "%s;%s", dir, old);
    else snprintf(buf, sizeof(buf), "%s", dir);
#else
    if (old && *old) snprintf(buf, sizeof(buf), "%s:%s", dir, old);
    else snprintf(buf, sizeof(buf), "%s", dir);
#endif
    set_env("PATH", buf);
}

/* The runner executes this harness BEFORE loading the twin, so the twin
 * cannot build the fake tools for us on a clean tree. Build missing/stale
 * shims here: exe_dir is tests/watercup/build, sources live in
 * ../gates/<this gate>/. */
static int file_exists(const char *p) {
    FILE *f = fopen(p, "rb");
    if (f) { fclose(f); return 1; }
    return 0;
}

static void ensure_shim(const char *exe_dir, const char *exe_name,
                        const char *gate_rel, const char *src_name) {
    char exe[GATE_PATH_BUF];
    char src[GATE_PATH_BUF];
    snprintf(exe, sizeof(exe), "%s/%s", exe_dir, exe_name);
    snprintf(src, sizeof(src), "%s/%s/%s", exe_dir, gate_rel, src_name);
    struct stat est, sst;
    if (file_exists(exe) && stat(exe, &est) == 0 && stat(src, &sst) == 0 &&
        est.st_mtime >= sst.st_mtime) {
        return;
    }
    if (!file_exists(src)) return;
#ifdef _WIN32
    /* No system(): cmd /c quote-stripping mangles quoted compiler paths.
     * Spawn the compiler by argv instead -- no shell parsing at all. */
    const char *env_cc = getenv("WATERCUP_CC");
    if (env_cc && *env_cc) {
        const char *args[] = {env_cc, "-O2", "-o", exe, src, NULL};
        int r = (strchr(env_cc, '/') || strchr(env_cc, '\\'))
            ? _spawnv(_P_WAIT, env_cc, args) : _spawnvp(_P_WAIT, env_cc, args);
        if (r == 0 && file_exists(exe)) return;
    }
    if (file_exists(GATE_WINLIBS_GCC)) {
        const char *args[] = {GATE_WINLIBS_GCC, "-O2", "-o", exe, src, NULL};
        if (_spawnv(_P_WAIT, GATE_WINLIBS_GCC, args) == 0 && file_exists(exe)) return;
    }
    {
        const char *search[] = {"gcc", "cc"};
        size_t i;
        for (i = 0; i < sizeof(search) / sizeof(search[0]); i++) {
            const char *args[] = {search[i], "-O2", "-o", exe, src, NULL};
            if (_spawnvp(_P_WAIT, search[i], args) == 0 && file_exists(exe)) return;
        }
    }
#else
    const char *ccs[] = {"gcc", "cc"};
    size_t i;
    for (i = 0; i < sizeof(ccs) / sizeof(ccs[0]); i++) {
        char cmd[GATE_LOG_BUF];
        snprintf(cmd, sizeof(cmd), "'%s' -O2 -o '%s' '%s'", ccs[i], exe, src);
        if (system(cmd) == 0 && file_exists(exe)) return;
    }
#endif
}

static void read_log_desc(char *out, size_t outsz) {
    FILE *f = fopen("shim.log", "rb");
    out[0] = 0;
    if (!f) return;
    size_t o = 0;
    int c;
    int last_semi = 1;
    while ((c = fgetc(f)) != EOF && o + 1 < outsz) {
        if (c == 10 || c == 13) {
            if (!last_semi && o + 1 < outsz) { out[o++] = ';'; last_semi = 1; }
            continue;
        }
        out[o++] = (char)c;
        last_semi = 0;
    }
    fclose(f);
    if (o > 0 && out[o - 1] == ';') out[--o] = 0;
    out[o] = 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_has_clipboard_image <mode>...\n", argv[0]); return 2; }
    const char *shim_dir = getenv("WC_SHIM_DIR");
    char dirbuf[GATE_PATH_BUF];
    dirbuf[0] = 0;
    if (!shim_dir || !*shim_dir) {
#ifdef _WIN32
        if (GetModuleFileNameA(NULL, dirbuf, (DWORD)sizeof(dirbuf)) > 0) {
            char *sep = strrchr(dirbuf, '\\');
            if (sep) *sep = 0;
        }
#else
        ssize_t k = readlink("/proc/self/exe", dirbuf, sizeof(dirbuf) - 1);
        if (k > 0) {
            dirbuf[k] = 0;
            char *sep = strrchr(dirbuf, '/');
            if (sep) *sep = 0;
        }
#endif
        if (!dirbuf[0]) snprintf(dirbuf, sizeof(dirbuf), ".");
        shim_dir = dirbuf;
    }
#ifdef _WIN32
    ensure_shim(shim_dir, "powershell.exe", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
    ensure_shim(shim_dir, "pwsh.exe", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
    ensure_shim(shim_dir, "wl-paste.exe", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c");
    ensure_shim(shim_dir, "xclip.exe", "../gates/port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c");
    ensure_shim(shim_dir, "osascript.exe", "../gates/real__hermes_cli_clipboard_py__save_clipboard_image", "fake_osascript.c");
#else
    ensure_shim(shim_dir, "powershell", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
    ensure_shim(shim_dir, "pwsh", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
    ensure_shim(shim_dir, "wl-paste", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c");
    ensure_shim(shim_dir, "xclip", "../gates/port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c");
    ensure_shim(shim_dir, "osascript", "../gates/real__hermes_cli_clipboard_py__save_clipboard_image", "fake_osascript.c");
#endif
    prepend_path(shim_dir);
    int i;
    for (i = 2; i < argc; i++) {
        remove("shim.log");
        {
            const char *m = argv[i];
            const char *plat = "linux";
            const char *psm = "hasnone", *wlm = "notypes", *xcm = "notarget", *osam = "none";
            int wd = 0;
            remove("furl_src.jpg");
            if (strcmp(m, "win32-has1") == 0) { plat = "win32"; psm = "has1"; }
            else if (strcmp(m, "win32-hasnone") == 0) { plat = "win32"; }
            else if (strcmp(m, "linux-wayland") == 0) { wd = 1; wlm = "png"; }
            else if (strcmp(m, "linux-xclip") == 0) { xcm = "png"; }
            else if (strcmp(m, "linux-none") == 0) { wd = 1; }
            else if (strcmp(m, "darwin-png") == 0) { plat = "darwin"; osam = "png"; }
            else if (strcmp(m, "darwin-furl-missing") == 0) { plat = "darwin"; osam = "furl"; }
            else if (strcmp(m, "darwin-furl-present") == 0) {
                plat = "darwin"; osam = "furl";
                static const unsigned char jb[] = {'F', 'F', 'I', 'F', '-', 'W', 'C', 'U', 'P'};
                FILE *ff = fopen("furl_src.jpg", "wb");
                if (ff) { fwrite(jb, 1, sizeof(jb), ff); fclose(ff); }
            }
            clipboard_reset_ps_exe_cache();
            clipboard_linux_set_wsl_override(0);
            set_env("CLIP_WC_PLATFORM", plat);
            set_env("WC_PS_MODE", psm);
            set_env("WC_WL_MODE", wlm);
            set_env("WC_XCLIP_MODE", xcm);
            set_env("WC_OSA_MODE", osam);
            set_env("WC_FURL_PATH", "furl_src.jpg");
            set_env("WAYLAND_DISPLAY", wd ? ":1" : "");
        }
        set_env("WC_SHIM_LOG", "shim.log");
        WCUP_BEGIN("clipboard_has_clipboard_image");
        bool res = clipboard_has_clipboard_image();
        char log_desc[1024];
        char packed[1280];
        read_log_desc(log_desc, sizeof(log_desc));
        snprintf(packed, sizeof(packed), "r%d|%s", res ? 1 : 0, log_desc);
        WCUP_VALSTR(packed);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_has_clipboard_image");
    }
    return 0;
}
