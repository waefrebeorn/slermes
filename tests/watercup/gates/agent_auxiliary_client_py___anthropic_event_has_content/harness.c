
/* Water-cup harness: _anthropic_event_has_content (pure predicate over a stream event).
 * Fixture is the event as JSON text; both sides parse it into an object and ask the same question.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int ac_anthropic_event_has_content(const json_t *event);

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
        WCUP_BEGIN("ac_anthropic_event_has_content");
        b64d(argv[a], text, sizeof text);
        json_t *ev = json_parse(text, NULL);
        if (!ev) { fprintf(stderr, "HARNESS DEFECT: fixture is not JSON\n"); exit(3); }
        int got = ac_anthropic_event_has_content(ev);
        json_free(ev);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("AUX_DBG")) fprintf(stderr, "TXT[%s] ev=[%s]\n", cupbuf, text);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("ac_anthropic_event_has_content");
    }
    return 0;
}
