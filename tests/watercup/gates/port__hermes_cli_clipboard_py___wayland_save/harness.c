/* gate: port__hermes_cli_clipboard_py___wayland_save
 *
 * Observable = return + dest state/bytes + dest.bmp state + combined
 * wl-paste/convert argv log. Fixtures drive two fake tools on PATH
 * (fake_wl_paste.c / fake_convert.c built into tests/watercup/build/):
 * WC_WL_MODE=png|jpeg|jpeg-empty|notypes|typesrc1|pastefail, plus
 * jpeg-noconvert (WC_CONVERT_MODE=fail). typesrc1 pins LIVE treating a
 * nonzero --list-types exit as no types at all.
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

extern bool clipboard_wayland_save(const char *out_path);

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

static void file_desc(const char *name, char *out, size_t outsz) {
    FILE *f = fopen(name, "rb");
    if (!f) { snprintf(out, outsz, "missing"); return; }
    unsigned char buf[64];
    size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    if (n == 0) { snprintf(out, outsz, "empty"); return; }
    size_t o = 0;
    o += (size_t)snprintf(out + o, outsz - o, "hex:");
    size_t i;
    for (i = 0; i < n && o + 3 < outsz; i++) {
        o += (size_t)snprintf(out + o, outsz - o, "%02x", buf[i]);
    }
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
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_wayland_save <mode>...\n", argv[0]); return 2; }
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
{
        /* Fake convert lives in build/shims/, NOT beside this exe: on
         * Windows both LIVE (CreateProcess) and the port resolve
         * "convert" via cwd -> System32 -> PATH, so beside-the-exe fakes
         * would be found by the C side's step-1 directory while Python
         * finds NTFS convert.exe in System32 first. In shims/ it is only
         * reachable via PATH (POSIX behaviour; on Windows System32 still
         * wins, exactly as it does for LIVE). */
        char shimsdir[GATE_PATH_BUF];
        snprintf(shimsdir, sizeof(shimsdir), "%s/shims", shim_dir);
#ifdef _WIN32
        _mkdir(shimsdir);
        ensure_shim(shim_dir, "wl-paste.exe", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c");
        ensure_shim(shim_dir, "shims/convert.exe", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_convert.c");
#else
        mkdir(shimsdir, 0755);
        ensure_shim(shim_dir, "wl-paste", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c");
        ensure_shim(shim_dir, "shims/convert", "../gates/port__hermes_cli_clipboard_py___wayland_save", "fake_convert.c");
#endif
        prepend_path(shim_dir);
        prepend_path(shimsdir);
    }
    int i;
    for (i = 2; i < argc; i++) {
        remove("dest.bin");
        remove("dest.bmp");
        remove("shim.log");
        set_env("WC_WL_MODE", argv[i]);
        set_env("WC_CONVERT_MODE", strcmp(argv[i], "jpeg-noconvert") == 0 ? "fail" : "ok");
        set_env("WC_SHIM_LOG", "shim.log");
        WCUP_BEGIN("clipboard_wayland_save");
        bool res = clipboard_wayland_save("dest.bin");
        char dest_desc[256];
        char bmp_desc[256];
        char log_desc[1024];
        char packed[2048];
        file_desc("dest.bin", dest_desc, sizeof(dest_desc));
        file_desc("dest.bmp", bmp_desc, sizeof(bmp_desc));
        read_log_desc(log_desc, sizeof(log_desc));
        snprintf(packed, sizeof(packed), "r%d|d%s|b%s|%s", res ? 1 : 0, dest_desc, bmp_desc, log_desc);
        WCUP_VALSTR(packed);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_wayland_save");
    }
    return 0;
}
