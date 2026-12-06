/* Fake xclip for the PATH-shim water-cup gate (port__..._xclip_save).
 *
 * The reference's real output is the argv and payload it hands the tool, so
 * the gate cups (return + dest bytes + this shim's argv log). Behaviour is
 * selected per fixture by WC_XCLIP_MODE:
 *   png       TARGETS -> "image/png" rc0;  save -> PNG payload rc0
 *   png_rc1   TARGETS -> "image/png" rc1;  save -> PNG payload rc0
 *             (_xclip_save's probe ok() ignores the exit code, unlike
 *             _xclip_has_image -- this mode exists to pin that down)
 *   notarget  TARGETS -> no image/png rc0; save must never be called
 *   empty     TARGETS -> "image/png" rc0;  save -> no bytes rc0
 *   fail      TARGETS -> "image/png" rc0;  save -> no bytes rc3
 *
 * Must be a real .exe on Windows: CreateProcess cannot execute a .bat
 * without shell=True, so subprocess.run(['xclip', ...]) would raise
 * OSError 193 even if shutil.which found the batch file. Built into
 * tests/watercup/build/ (gitignored) by the twin when missing/stale.
 * Payload bytes are numeric so no escape survives text-mode translation
 * ambiguity; stdout is forced binary on Windows regardless.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static const unsigned char PAYLOAD[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10, 'W', 'C', 'U', 'P'};

int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const char *log = getenv("WC_SHIM_LOG");
    if (log && *log) {
        FILE *f = fopen(log, "ab");
        if (f) {
            int i;
            for (i = 1; i < argc; i++) fprintf(f, "%s%s", i > 1 ? " " : "", argv[i]);
            fputc(10, f);
            fclose(f);
        }
    }
    const char *mode = getenv("WC_XCLIP_MODE");
    if (!mode) mode = "png";
    int targets = 0;
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "TARGETS") == 0) targets = 1;
    }
    if (targets) {
        if (strcmp(mode, "notarget") == 0) {
            fputs("UTF8_STRING\n", stdout);
            return 0;
        }
        if (strcmp(mode, "png_rc1") == 0) {
            fputs("image/png\n", stdout);
            return 1;
        }
        fputs("image/png\nUTF8_STRING\n", stdout);
        return 0;
    }
    {
        int stdin_mode = 0;
        int i2;
        for (i2 = 1; i2 < argc; i2++) {
            if (strcmp(argv[i2], "-in") == 0) stdin_mode = 1;
        }
        if (stdin_mode) {
            char hex[8192];
            size_t o = 0;
            int c;
#ifdef _WIN32
            _setmode(_fileno(stdin), 0x8000);
#endif
            while ((c = getchar()) != EOF && o + 3 < sizeof(hex)) {
                o += (size_t)snprintf(hex + o, sizeof(hex) - o, "%02x", c);
            }
            hex[o] = '\0';
            const char *log2 = getenv("WC_SHIM_LOG");
            if (log2 && *log2) {
                FILE *f2 = fopen(log2, "ab");
                if (f2) { fprintf(f2, " stdin:%s\n", hex); fclose(f2); }
            }
            return strcmp(mode, "textfail") == 0 ? 1 : 0;
        }
    }
    if (strcmp(mode, "fail") == 0) return 3;
    if (strcmp(mode, "empty") == 0) return 0;
    fwrite(PAYLOAD, 1, sizeof(PAYLOAD), stdout);
    return 0;
}
