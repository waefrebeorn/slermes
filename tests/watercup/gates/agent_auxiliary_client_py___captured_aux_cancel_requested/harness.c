
/* Water-cup harness: _captured_aux_cancel_requested.
 * Fixture is the VALUE the cancellation source answers. The reference takes a callable and bool()s its
 * result; the port takes that result already evaluated, so the fixture is the value itself.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool auxc_captured_aux_cancel_requested(int captured);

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
        WCUP_BEGIN("auxc_captured_aux_cancel_requested");
        b64d(argv[a], text, sizeof text);
        int captured = atoi(text);
        bool got = auxc_captured_aux_cancel_requested(captured);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("CANC_DBG")) fprintf(stderr, "TXT[%s] value=[%d]\n", cupbuf, captured);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("auxc_captured_aux_cancel_requested");
    }
    return 0;
}
