/* gate: port__hermes_cli_clipboard_py___write_clipboard_commands
 *
 * Fixture = "platform;wsl;wayland;data". Both sides build LIVE's
 * candidate list: platform branches, WSL/Wayland env gating, base64
 * Set-Clipboard script for PowerShell entries. Cup = the JSON packing
 * of [argv, use_stdin] pairs (twin packs LIVE's (argv, kwargs) list the
 * same way). Platform/WSL selection goes through the port's
 * CLIP_WC_PLATFORM/CLIP_WC_WSL overrides; the twin patches
 * sys.platform and mod._is_wsl to the same fixture values.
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

extern char *clipboard_write_clipboard_commands(const char *arg);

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
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_write_clipboard_commands <mode>...\n", argv[0]); return 2; }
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
#else
    ensure_shim(shim_dir, "powershell", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
    ensure_shim(shim_dir, "pwsh", "../gates/port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c");
#endif
    prepend_path(shim_dir);
    int i;
    for (i = 2; i < argc; i++) {
        char *fixture = argv[i];
        char *s1 = strchr(fixture, ';');
        char *s2 = s1 ? strchr(s1 + 1, ';') : NULL;
        char *s3 = s2 ? strchr(s2 + 1, ';') : NULL;
        const char *platform = "linux";
        const char *wsl = "0";
        const char *wayland = "0";
        const char *data = fixture;
        if (s1 && s2 && s3) {
            *s1 = '\0'; *s2 = '\0'; *s3 = '\0';
            platform = fixture;
            wsl = s1 + 1;
            wayland = s2 + 1;
            data = s3 + 1;
        }
        /* data rides as hex: raw non-ASCII argv is mangled in transit on Windows */
        static char databuf[4096];
        {
            size_t hl = strlen(data), di;
            for (di = 0; di + 1 < hl && di / 2 < sizeof(databuf) - 1; di += 2) {
                int hi = (data[di] >= '0' && data[di] <= '9') ? data[di] - '0' : (data[di] >= 'a' && data[di] <= 'f') ? data[di] - 'a' + 10 : (data[di] >= 'A' && data[di] <= 'F') ? data[di] - 'A' + 10 : 0;
                int lo = (data[di + 1] >= '0' && data[di + 1] <= '9') ? data[di + 1] - '0' : (data[di + 1] >= 'a' && data[di + 1] <= 'f') ? data[di + 1] - 'a' + 10 : (data[di + 1] >= 'A' && data[di + 1] <= 'F') ? data[di + 1] - 'A' + 10 : 0;
                databuf[di / 2] = (char)(hi * 16 + lo);
            }
            databuf[di / 2] = '\0';
            data = databuf;
        }
        set_env("CLIP_WC_PLATFORM", platform);
        set_env("CLIP_WC_WSL", wsl);
        set_env("WAYLAND_DISPLAY", strcmp(wayland, "1") == 0 ? ":1" : "");
        WCUP_BEGIN("clipboard_write_clipboard_commands");
        char *res = clipboard_write_clipboard_commands(data);
        WCUP_VALSTR(res ? res : "");
        free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_write_clipboard_commands");
    }
    return 0;
}
