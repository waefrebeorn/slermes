
/* Water-cup harness: _looks_like_desktop_control_plane(cmdline).
 * Input is base64 of the raw command line. The previous harness called gap_sentinel(), which returns a
 * constant -- it never touched the port, so every fixture produced one cup and the gate could not prove
 * anything even with perfect fixtures.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int looks_like_desktop_control_plane(const char *cmdline);

static int b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0; int v = 0, bits = 0;
    for (const char *p = in; *p && o + 1 < cap; p++) {
        const char *q = strchr(T, *p); if (!q) break;
        v = (v << 6) | (int)(q - T); bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (char)((v >> bits) & 0xFF); }
    }
    out[o] = '\0'; return (int)o;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _looks_like_desktop_control_plane <b64>...\n", argv[0]); return 2; }
    static char text[8192];
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("_looks_like_desktop_control_plane");
        b64d(argv[a], text, sizeof text);
        int got = looks_like_desktop_control_plane(text);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("DCP_DBG")) fprintf(stderr, "TXT[%s] cmd=[%s]\n", cupbuf, text);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_desktop_control_plane");
    }
    return 0;
}
