/* t_port_ccd.c — oracle harness for _cli_config_defaults.
 * Emits {"tag":"ccd","case":0,"out":<json string>}. */
#include "port_cli_config_load.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    json_t *d = ccl_cli_config_defaults();
    char *s = json_serialize(d);
    printf("{\"tag\":\"ccd\",\"case\":0,\"out\":");
    if (!s) { fputs("null", stdout); }
    else {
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
    printf("}\n");
    free(s); json_free(d);
    return 0;
}
