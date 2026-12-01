/* t_port_gateway_drain_control.c — self-driving oracle harness for
 * src/gateway/drain_control.c (gateway/drain_control.py marker contract).
 *
 * Prints one JSON line per case: {"case","in":{...},"out":<answer>}.
 * tests/oracle_gateway_drain_control.py recomputes the answer from the LIVE
 * Python module -- the `out` here is only the question.
 *
 * Two shapes matter for comparability:
 *   write*        -> `in` names the principal/flags, `out` is the payload the
 *                    port wrote. `requested_at` is wall-clock, so the oracle
 *                    compares every other field.
 *   read_present  -> `in.marker` is the exact marker text on disk, so the
 *                    oracle can put the same bytes in its own HERMES_HOME and
 *                    call the live reader.
 *
 * The harness used to key its lines "t" instead of "case", so the fixture
 * builder kept 0 cases and the area measured nothing.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "drain_control.h"

static char *js(const char *s) {
    static char bufs[8][2048];
    static int bi = 0; char *b = bufs[bi]; bi = (bi + 1) % 8;
    char *q = b; *q++ = '"';
    for (const char *p = s; p && *p && q - b < 2000; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '"' || c == '\\') { *q++ = '\\'; *q++ = c; }
        else if (c == '\n') { *q++ = '\\'; *q++ = 'n'; }
        else if (c == '\r') { *q++ = '\\'; *q++ = 'r'; }
        else if (c == '\t') { *q++ = '\\'; *q++ = 't'; }
        else if (c < 0x20) q += sprintf(q, "\\u%04x", c);
        else *q++ = (char)c;
    }
    *q++ = '"'; *q = '\0';
    return b;
}

static void write_raw(const char *home, const char *body)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/.drain_request.json", home);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fputs(body, f);
    fclose(f);
}

int main(void) {
    char home[512];
    const char *base = getenv("TMPDIR");
    if (!base || !*base) base = getenv("TEMP");
    if (!base || !*base) base = getenv("TMP");
    if (!base || !*base) base = ".";
    snprintf(home, sizeof(home), "%s/slermes_drain_%ld", base, (long)getpid());
    mkdir(home, 0700);
    gateway_drain_control_clear_drain_request(home);

    /* read when absent -> null */
    char *r0 = gateway_drain_control_read_drain_request(home);
    printf("{\"case\":\"read_absent\",\"in\":{},\"out\":%s}\n", r0 ? js(r0) : "null");
    free(r0);

    /* write: default principal, notification not suppressed */
    char *w = gateway_drain_control_write_drain_request("drain-control", false, home);
    printf("{\"case\":\"write\",\"in\":{\"principal\":\"drain-control\",\"suppress\":false},"
           "\"out\":%s}\n", js(w));

    /* read back what was written */
    char *r1 = gateway_drain_control_read_drain_request(home);
    printf("{\"case\":\"read_present\",\"in\":{\"marker\":%s},\"out\":%s}\n",
           js(w), r1 ? js(r1) : "null");
    free(r1);
    free(w);

    /* rewrite refresh: other principal + notification suppressed */
    char *w2 = gateway_drain_control_write_drain_request("ops", true, home);
    printf("{\"case\":\"write_suppress\",\"in\":{\"principal\":\"ops\",\"suppress\":true},"
           "\"out\":%s}\n", js(w2));

    char *r2 = gateway_drain_control_read_drain_request(home);
    printf("{\"case\":\"read_refreshed\",\"in\":{\"marker\":%s},\"out\":%s}\n",
           js(w2), r2 ? js(r2) : "null");
    free(r2);
    free(w2);

    /* malformed marker reads as {} (fail-safe toward quiescing, never raises) */
    write_raw(home, "{not json");
    char *r3 = gateway_drain_control_read_drain_request(home);
    printf("{\"case\":\"read_malformed\",\"in\":{\"marker\":\"{not json\"},\"out\":%s}\n",
           r3 ? js(r3) : "null");
    free(r3);

    /* a JSON non-object is not a marker body either */
    write_raw(home, "[]");
    char *r4 = gateway_drain_control_read_drain_request(home);
    printf("{\"case\":\"read_nonobject\",\"in\":{\"marker\":\"[]\"},\"out\":%s}\n",
           r4 ? js(r4) : "null");
    free(r4);

    /* clear: true when a marker existed, false when absent (idempotent) */
    (void)gateway_drain_control_write_drain_request("drain-control", false, home);
    bool cleared = gateway_drain_control_clear_drain_request(home);
    printf("{\"case\":\"clear\",\"in\":{\"present\":true},\"out\":%d}\n", cleared ? 1 : 0);

    bool cleared2 = gateway_drain_control_clear_drain_request(home);
    printf("{\"case\":\"clear_again\",\"in\":{\"present\":false},\"out\":%d}\n", cleared2 ? 1 : 0);
    return 0;
}
