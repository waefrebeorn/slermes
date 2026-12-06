/* gate: port__hermes_cli_clipboard_py___xclip_save
 *
 * Observable = return + dest state/bytes + shim argv log. A bare bool is a
 * constant False on any host without a real xclip, so five fixtures would
 * cup one answer and prove nothing -- the old NON_DISCRIMINATING gate.
 * The fake xclip (fake_xclip.c, built into tests/watercup/build/) goes
 * first on PATH and WC_XCLIP_MODE picks its behaviour per fixture, so the
 * cup varies with the fixture. dest/shim.log are relative to the harness
 * sandbox cwd; paths never enter the cup.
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

extern bool clipboard_xclip_save(const char *out_path);

static void set_env(const char *k, const char *v) {
#ifdef _WIN32
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

static void prepend_path(const char *dir) {
    const char *old = getenv("PATH");
    char buf[8192];
    if (!dir || !*dir) return;
    if (old && *old) {
#ifdef _WIN32
        snprintf(buf, sizeof(buf), "%s;%s", dir, old);
#else
        snprintf(buf, sizeof(buf), "%s:%s", dir, old);
#endif
    } else {
        snprintf(buf, sizeof(buf), "%s", dir);
    }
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
    char exe[4096];
    char src[4096];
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
    const char *own_argv0 = "C:/winlibs/mingw64/bin/gcc.exe";
    if (file_exists(own_argv0)) {
        const char *args[] = {own_argv0, "-O2", "-o", exe, src, NULL};
        if (_spawnv(_P_WAIT, own_argv0, args) == 0 && file_exists(exe)) return;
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
        char cmd[8192];
        snprintf(cmd, sizeof(cmd), "'%s' -O2 -o '%s' '%s'", ccs[i], exe, src);
        if (system(cmd) == 0 && file_exists(exe)) return;
    }
#endif
}

static void read_dest_desc(char *out, size_t outsz) {
    FILE *f = fopen("dest.bin", "rb");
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
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_xclip_save <mode>...\n", argv[0]); return 2; }
    const char *shim_dir = getenv("WC_SHIM_DIR");
    char dirbuf[4096];
    dirbuf[0] = 0;
    if (!shim_dir || !*shim_dir) {
        /* The runner invokes us as build/<gate>.exe with cwd=sandbox, so a
         * relative dirname(argv[0]) prepended to PATH resolves inside the
         * sandbox and xclip is never found. Resolve our own exe dir
         * absolutely instead. */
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
        if (!dirbuf[0]) {
            const char *slash = strrchr(argv[0], '/');
            const char *bslash = strrchr(argv[0], '\\');
            const char *sep = slash > bslash ? slash : bslash;
            if (sep && sep != argv[0]) {
                size_t dl = (size_t)(sep - argv[0]);
                if (dl >= sizeof(dirbuf)) dl = sizeof(dirbuf) - 1;
                memcpy(dirbuf, argv[0], dl);
                dirbuf[dl] = 0;
            } else {
                snprintf(dirbuf, sizeof(dirbuf), ".");
            }
        }
        shim_dir = dirbuf;
    }
#ifdef _WIN32
    ensure_shim(shim_dir, "xclip.exe", "../gates/port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c");
#else
    ensure_shim(shim_dir, "xclip", "../gates/port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c");
#endif
    prepend_path(shim_dir);
    int i;
    for (i = 2; i < argc; i++) {
        remove("dest.bin");
        remove("shim.log");
        set_env("WC_XCLIP_MODE", argv[i]);
        set_env("WC_SHIM_LOG", "shim.log");
        WCUP_BEGIN("clipboard_xclip_save");
        bool res = clipboard_xclip_save("dest.bin");
        char dest_desc[256];
        char log_desc[1024];
        char packed[1536];
        read_dest_desc(dest_desc, sizeof(dest_desc));
        read_log_desc(log_desc, sizeof(log_desc));
        snprintf(packed, sizeof(packed), "r%d|d%s|%s", res ? 1 : 0, dest_desc, log_desc);
        WCUP_VALSTR(packed);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_xclip_save");
    }
    return 0;
}
