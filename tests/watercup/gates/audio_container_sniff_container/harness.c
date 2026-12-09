/* gate: audio_container_sniff_container
 * Wired harness: hex-decodes argv bytes and calls the real
 * port pca_sniff_container (src/tools/audio_container.c).
 * The previous harness was a traced copy reimplementing the
 * sniff inline with per-arm WCUP_BRANCH folds -- it measured
 * the copy, not the port, and its dynamic branch folds could
 * never agree with the thin twin. Python fn moved from
 * tools/audio_container.py to speech/audio_container.py.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "watercup.h"

extern char *pca_sniff_container(const unsigned char *data, size_t len);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s sniff_container <hexbytes>...\n", argv[0]); return 2; }
    unsigned char data[256];
    for (int i = 2; i < argc; i++) {
        const char *hx = argv[i];
        size_t n = 0;
        for (const char *p = hx; p[0] && p[1] && n < sizeof data; p += 2)
            data[n++] = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
        WCUP_BEGIN("sniff_container");
        char *result = pca_sniff_container(data, n);
        WCUP_VALSTR(result ? result : "");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("sniff_container");
    }
    return 0;
}
