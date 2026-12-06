/* Fake pngpaste for the save_clipboard_image PATH-shim gate.
 * argv: [pngpaste, dest]. WC_PNGPASTE_MODE=ok writes the PNG payload to
 * dest rc0; anything else rc1 writing nothing. Logs to WC_SHIM_LOG.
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
            fprintf(f, "pngpaste|");
            for (i = 1; i < argc; i++) fprintf(f, "%s%s", i > 1 ? " " : "", argv[i]);
            fputc(10, f);
            fclose(f);
        }
    }
    const char *mode = getenv("WC_PNGPASTE_MODE");
    if (!mode || strcmp(mode, "ok") != 0) return 1;
    if (argc < 2) return 2;
    FILE *f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite(PNG_PAYLOAD, 1, sizeof(PNG_PAYLOAD), f);
    fclose(f);
    return 0;
}
