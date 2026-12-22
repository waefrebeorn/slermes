
/* Water-cup harness: _affordable_max_tokens_from_error.
 * Fixture is the exception TEXT. The port reads it from {"exc":{"message":...}} and answers a number or
 * null; the twin builds Exception(text) and str()s it, so both sides see the same string.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

typedef struct acf_io acf_io_t;
extern json_t *acf_affordable_max_tokens_from_error(acf_io_t *io, json_t *in);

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
    static char text[65536];
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("acf_affordable_max_tokens_from_error");
        b64d(argv[a], text, sizeof text);
        json_t *in = json_object();
        json_t *exc = json_object();
        json_set(exc, "message", json_string(text));
        json_set(in, "exc", exc);
        json_t *out = acf_affordable_max_tokens_from_error(NULL, in);
        char cupbuf[64];
        if (!out || out->type == JSON_NULL) snprintf(cupbuf, sizeof cupbuf, "null");
        else if (out->type == JSON_NUMBER) snprintf(cupbuf, sizeof cupbuf, "%lld", (long long)out->num_val);
        else snprintf(cupbuf, sizeof cupbuf, "other");
        if (getenv("AMT_DBG")) fprintf(stderr, "TXT[%s] msg=[%s]\n", cupbuf, text);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("acf_affordable_max_tokens_from_error");
        json_free(in);
        if (out) json_free(out);
    }
    return 0;
}
