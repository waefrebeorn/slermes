/* gate: real__tools_audio_container_py__sniff_audio_ext
 * Wired harness (was a GAP sentinel claiming no C port exists;
 * pca_sniff_audio_ext in src/tools/audio_container.c does):
 * hex-decodes argv bytes and calls the real port with the
 * default fallback ".ogg", mirroring the twin.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "watercup.h"

extern char *pca_sniff_audio_ext(const unsigned char *data, size_t len, const char *fallback_ext);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s sniff_audio_ext <hexbytes>...\n", argv[0]); return 2; }
    unsigned char data[256];
    for (int i = 2; i < argc; i++) {
        const char *hx = argv[i];
        size_t n = 0;
        for (const char *p = hx; p[0] && p[1] && n < sizeof data; p += 2)
            data[n++] = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
        WCUP_BEGIN("sniff_audio_ext");
        char *result = pca_sniff_audio_ext(data, n, ".ogg");
        WCUP_VALSTR(result ? result : "");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("sniff_audio_ext");
    }
    return 0;
}
