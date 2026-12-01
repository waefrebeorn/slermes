/*
 * t_port_gateway_response_filters.c — self-driving oracle harness for
 * port_gateway_response_filters.c (src/gateway/response_filters.c).
 *
 * Prints one JSON line per case: {"fn","case","in":{...},"out":<answer>}.
 * The `out` is only a QUESTION; tests/oracle_gateway_response_filters.py
 * recomputes it from the LIVE gateway/response_filters.py and compares.
 *
 * The former shape of this file was a PASS/FAIL harness carrying hand-written
 * expected values, so nothing ever measured it against Python: a wrong `exp`
 * and a wrong port agreed forever.
 */
#include "response_filters.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Control characters MUST be escaped: a raw 0x09 inside a JSON string makes
 * the whole line unparseable, and every consumer silently skips it. */
static void jstr(const char *s)
{
    if (!s) { fputs("null", stdout); return; }
    fputc('"', stdout);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        default:
            if (*p < 0x20) fprintf(stdout, "\\u%04x", *p);
            else fputc((char)*p, stdout);
        }
    }
    fputc('"', stdout);
}

int main(void)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);

    /* is_partial_silence_marker: streaming hold-back while the buffer could
     * still resolve to a silence marker. ASCII edges first, then the
     * non-English markers the LIVE set carries (zh-Hans sentinels and the
     * drifted 审核 label a cron lane emitted as its whole response). */
    static const char *const part[] = {
        "NO", "NO_", "NO_REPLY", "NO REPLY", "SIL", "SILENT", "[SILENT]", "[SIL",
        "hello", "NO_REPLY now", "", "   ", "NO_REPLY_EXTRA_LONG_TEXT",
        "xyz NO_REPLY", "noreply", "no reply", "silent",
        "NO_REPL", "[SILENT", "  no reply  ", "\tNO_REPLY", "NOX", "[",
        "静", "静默", "[静默", "沉默", "[沉默]", "审核", "[审核",
    };
    for (size_t i = 0; i < sizeof(part) / sizeof(part[0]); i++) {
        int got = cli_gateway_response_filters_is_partial_silence_marker(part[i]);
        printf("{\"fn\":\"partial\",\"case\":\"p_%zu\",\"in\":{\"text\":", i);
        jstr(part[i]);
        printf("},\"out\":%d}\n", got);
    }
    return 0;
}
