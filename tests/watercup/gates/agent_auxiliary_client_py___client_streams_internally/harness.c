
/* Water-cup harness: _client_streams_internally.
 * Fixture is the CLASS NAME of the client. The reference asks isinstance() over three adapter classes;
 * the port takes the adapter kind, so the question becomes the same mapping for both sides.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int aux__client_streams_internally_class(const char *class_name);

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
    if (argc < 3) { fprintf(stderr, "usage: %s <raw> <b64>\n", argv[0]); return 2; }
    static char text[512];
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("aux__client_streams_internally_class");
        b64d(argv[a], text, sizeof text);
        int got = aux__client_streams_internally_class(text);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("CSI_DBG")) fprintf(stderr, "TXT[%s] kind=[%s]\n", cupbuf, text);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("aux__client_streams_internally_class");
    }
    return 0;
}
