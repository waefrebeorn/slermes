/* t_port_session_managed_worker_log.c — oracle harness for worker_log_path.
 * Emits {"tag":"wlp","case":N,"profile":<json|null>,"out":<json string|null>}. */
#include "port_session_managed_worker_log.h"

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
        "C:\\Users\\eman5\\.hermes\\profiles\\main",
        "C:\\Users\\eman5",
        "C:\\Users\\eman5\\",
        "C:",
        "C:\\",
        "/home/eman5/.hermes",
        "\\\\server\\share",
        "relative/profile",
        "main",
        "",
        NULL,
    };
    size_t n = sizeof(profs) / sizeof(profs[0]);
    for (size_t i = 0; i < n; i++) {
        char *out = smwl_worker_log_path(profs[i]);
        printf("{\"tag\":\"wlp\",\"case\":%zu,\"profile\":", i);
        jstr(profs[i]);
        printf(",\"out\":");
        jstr(out);
        printf("}\n");
        free(out);
    }
    return 0;
}
