/* Fake wl-copy for the write_clipboard_text PATH-shim gate.
 * Drains stdin, logs "<tool>|<argv> stdin:<hex>" to WC_SHIM_LOG, returns
 * 0 unless WC_WLCOPY_MODE=fail. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

int main(int argc, char **argv) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    char hex[8192];
    size_t o = 0;
    int c;
    while ((c = getchar()) != EOF && o + 3 < sizeof(hex)) {
        o += (size_t)snprintf(hex + o, sizeof(hex) - o, "%02x", c);
    }
    hex[o] = '\0';
    const char *log = getenv("WC_SHIM_LOG");
    if (log && *log) {
        FILE *f = fopen(log, "ab");
        if (f) {
            int i;
            fprintf(f, "wl-copy|");
            for (i = 1; i < argc; i++) fprintf(f, "%s%s", i > 1 ? " " : "", argv[i]);
            fprintf(f, " stdin:%s\n", hex);
            fclose(f);
        }
    }
    const char *mode = getenv("WC_WLCOPY_MODE");
    return (mode && strcmp(mode, "fail") == 0) ? 1 : 0;
}
