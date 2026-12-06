/* Fake ImageMagick `convert` for the wayland_save PATH-shim gate.
 * argv is ["convert", in, "png:"+out] (the LIVE _convert_to_png leg).
 * Behaviour by WC_CONVERT_MODE: "ok" (default) writes the PNG payload to
 * the png: target and returns 0; "fail" returns 1 writing nothing.
 * Every invocation's argv[1..] is appended to WC_SHIM_LOG (shared with
 * the wl-paste shim, so the cup captures cross-tool call order).
 * Built into tests/watercup/build/ as convert.exe by the twin.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static const unsigned char PNG_PAYLOAD[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10, 'W', 'C', 'U', 'P'};

int main(int argc, char **argv) {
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
    const char *mode = getenv("WC_CONVERT_MODE");
    if (mode && strcmp(mode, "fail") == 0) return 1;
    if (argc < 3) return 2;
    const char *target = argv[argc - 1];
    if (strncmp(target, "png:", 4) != 0) return 2;
    FILE *f = fopen(target + 4, "wb");
    if (!f) return 2;
    fwrite(PNG_PAYLOAD, 1, sizeof(PNG_PAYLOAD), f);
    fclose(f);
    return 0;
}
