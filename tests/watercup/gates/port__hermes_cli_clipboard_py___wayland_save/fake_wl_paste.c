/* Fake wl-paste for the PATH-shim water-cup gate (port__..._wayland_save).
 * Behaviour by WC_WL_MODE:
 *   png          list -> image/png rc0;          paste -> PNG payload rc0
 *   jpeg         list -> image/jpeg rc0;         paste -> JPEG-ish bytes rc0
 *   jpeg-empty   list -> image/jpeg rc0;         paste -> no bytes rc0
 *   notypes      list -> UTF8_STRING only rc0;   paste never called
 *   typesrc1     list -> image/png rc1;          paste never called
 *                (LIVE treats rc!=0 as NO types, even with image/png shown)
 *   pastefail    list -> image/png rc0;          paste -> rc3
 * Every invocation's argv[1..] is appended to WC_SHIM_LOG.
 * Built into tests/watercup/build/ as wl-paste.exe by the twin.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static const unsigned char PNG_PAYLOAD[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10, 'W', 'C', 'U', 'P'};
static const unsigned char JPEG_PAYLOAD[] = {'F', 'F', 'I', 'F', '-', 'W', 'C', 'U', 'P'};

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
    const char *mode = getenv("WC_WL_MODE");
    if (!mode) mode = "png";
    int list_types = 0;
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--list-types") == 0) list_types = 1;
    }
    if (list_types) {
        if (strcmp(mode, "typesrc1") == 0) {
            fputs("image/png\n", stdout);
            return 1;
        }
        if (strcmp(mode, "notypes") == 0) {
            fputs("UTF8_STRING\n", stdout);
            return 0;
        }
        if (strncmp(mode, "jpeg", 4) == 0) {
            fputs("image/jpeg\nUTF8_STRING\n", stdout);
            return 0;
        }
        fputs("image/png\nUTF8_STRING\n", stdout);
        return 0;
    }
    if (strcmp(mode, "pastefail") == 0) return 3;
    if (strcmp(mode, "jpeg-empty") == 0) return 0;
    if (strncmp(mode, "jpeg", 4) == 0 || strcmp(mode, "jpeg-noconvert") == 0) {
        fwrite(JPEG_PAYLOAD, 1, sizeof(JPEG_PAYLOAD), stdout);
        return 0;
    }
    fwrite(PNG_PAYLOAD, 1, sizeof(PNG_PAYLOAD), stdout);
    return 0;
}
