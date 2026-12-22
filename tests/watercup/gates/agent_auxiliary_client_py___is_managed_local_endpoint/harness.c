
/* Water-cup harness: _is_managed_local_endpoint.
 * Fixture is {"base_url":..., "managed":...}: the managed netloc normally comes from the supervisor's state
 * file, so it is INJECTED here -- that is the seam, not a convenience.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int is_managed_local_endpoint(const char *base_url, const char *managed_netloc);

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
        WCUP_BEGIN("is_managed_local_endpoint");
        b64d(argv[a], text, sizeof text);
        json_t *spec = json_parse(text, NULL);
        if (!spec) { fprintf(stderr, "HARNESS DEFECT: fixture is not JSON\n"); exit(3); }
        const char *base = json_get_str(spec, "base_url", NULL);
        const char *managed = json_get_str(spec, "managed", NULL);
        int got = is_managed_local_endpoint(base, managed);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("MLE_DBG")) fprintf(stderr, "TXT[%s] base=[%s] managed=[%s]\n", cupbuf,
                                       base ? base : "", managed ? managed : "");
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_managed_local_endpoint");
        json_free(spec);
    }
    return 0;
}
