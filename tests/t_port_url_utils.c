/* t_port_url_utils.c — oracle harness for format_url_host. */
#include "port_url_utils.h"

#include <stdio.h>
#include <stdlib.h>

static void jstr(const char *s)
{
    if (!s) { fputs("null", stdout); return; }
    fputc('"', stdout);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        /* Control characters MUST be escaped. Written raw they produced {"in":"a<TAB>b"} -- invalid JSON that
         * every consumer silently skips (json.loads rejects a bare 0x09 inside a string), so a fixture containing a
         * tab made its line unmeasurable and the failure looked like a weak oracle instead of a broken harness. */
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

    static const char *const hosts[] = {
        NULL, "", "   ", "example.com", "  example.com  ", "\texample.com\n",
        "::1", "fe80::1%eth0", "[::1]", "[fe80::1%eth0]", "[fe80::1%25eth0]",
        "[example.com]", "[]", "[", "]", "[::1", "::1]",
        "2001:db8::1", "[2001:db8::1]", "host:8080", "[host:8080]",
        "192.168.1.1", "  [ ::1 ]  ", "a:b:c",
    };
    size_t n = sizeof(hosts) / sizeof(hosts[0]);
    for (size_t i = 0; i < n; i++) {
        char *out = format_url_host(hosts[i]);
        printf("{\"case\":\"u_%zu\",\"in\":", i);
        jstr(hosts[i]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }
    return 0;
}
