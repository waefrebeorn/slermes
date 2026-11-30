/* t_port_run_inbound_unauthorized.c — oracle harness for pairing_profile_arg.
 * Emits {"tag":"pair","profile":<json|null>,"out":<json string>}. */
#include "port_run_inbound_unauthorized.h"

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
    static const char *const profs[] = {
        "work", "default", "", "my-prod", "default2", "a b",
        "default", NULL,
    };
    size_t n = sizeof(profs) / sizeof(profs[0]);
    for (size_t i = 0; i < n; i++) {
        char *out = run_inbound_pairing_profile_arg(profs[i]);
        printf("{\"tag\":\"pair\",\"case\":%zu,\"profile\":", i);
        jstr(profs[i]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }
    printf("{\"tag\":\"pair\",\"case\":%zu,\"profile\":999,\"out\":", n);
    char *out = run_inbound_pairing_profile_arg(NULL);
    jstr(out);
    printf("}\n");
    free(out);
    return 0;
}
