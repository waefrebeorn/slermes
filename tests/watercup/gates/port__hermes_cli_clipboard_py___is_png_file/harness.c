/* gate: port__hermes_cli_clipboard_py___is_png_file
 *
 * Fixture = hex-encoded file content ("missing" = absent file). The
 * harness materializes fixture.bin in the sandbox cwd, then calls the
 * port. LIVE compares the full 8-byte PNG signature; the 4-byte prefix
 * fixture discriminates ports that check only the magic prefix.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool clipboard_is_png_file(const char *path);

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void write_fixture(const char *input) {
    remove("fixture.bin");
    if (strcmp(input, "missing") == 0) return;
    size_t len = strlen(input);
    FILE *f = fopen("fixture.bin", "wb");
    if (!f) return;
    size_t i;
    for (i = 0; i + 1 < len; i += 2) {
        int hi = hexval((unsigned char)input[i]);
        int lo = hexval((unsigned char)input[i + 1]);
        if (hi < 0 || lo < 0) break;
        fputc(hi * 16 + lo, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_is_png_file <hex|missing>...\n", argv[0]); return 2; }
    int i;
    for (i = 2; i < argc; i++) {
        write_fixture(argv[i]);
        WCUP_BEGIN("clipboard_is_png_file");
        bool result = clipboard_is_png_file("fixture.bin");
        WCUP_VALSTR(result ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_is_png_file");
    }
    return 0;
}
