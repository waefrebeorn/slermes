/* t_port_auth_commands.c — oracle harness for _display_source +
 * _classify_exhausted_status. Emits {"tag","source"/"code","reason","message","out"} */
#include "port_auth_commands.h"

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

    /* _display_source */
    {
        static const char *const srcs[] = {
            "manual:keyboard", "manual:api", "openai", "manual:", "manual:cli",
            "manual:AB C", "manual", "", NULL,
        };
        for (size_t i = 0; i < sizeof(srcs)/sizeof(srcs[0]); i++) {
            char *o = acm_display_source(srcs[i]);
            printf("{\"tag\":\"ds\",\"source\":");
            jstr(srcs[i]); printf(",\"out\":"); jstr(o); printf("}\n");
            free(o);
        }
    }
    /* _classify_exhausted_status: code, reason, message */
    {
        struct { const char *c; const char *r; const char *m; } cases[] = {
            {"429", "", ""}, {"401", "", ""}, {"200", "rate_limit", ""},
            {"200", "", "quota exceeded"}, {"200", "", ""}, {"503", "unauthorized_request", ""},
            {"403", "", "expired token"}, {"400", "AUTH FAILED", ""}, {"401", "", "UNAUTHORIZED"},
            {NULL, "invalid_token", ""}, {"200", "", "too many requests"},
            {NULL, "", ""}, {"429", "auth", ""}, {"307", "forbidden", "nope"},
        };
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); i++) {
            char *o = acm_classify_exhausted(cases[i].c, cases[i].r, cases[i].m);
            printf("{\"tag\":\"classify\",\"code\":");
            jstr(cases[i].c);
            printf(",\"reason\":"); jstr(cases[i].r);
            printf(",\"message\":"); jstr(cases[i].m);
            printf(",\"out\":"); jstr(o); printf("}\n");
            free(o);
        }
    }
    /* _format_exhausted_status wait-string core */
    {
        static const long long rems[] = { 3661, 90, 5, 7200, 0, 90061, 59, 1, 259205 };
        for (size_t i = 0; i < sizeof(rems)/sizeof(rems[0]); i++) {
            char *o = acm_format_wait_left(rems[i]);
            printf("{\"tag\":\"wait\",\"remaining\":%lld,\"out\":", rems[i]);
            jstr(o); printf("}\n");
            free(o);
        }
    }
    return 0;
}
