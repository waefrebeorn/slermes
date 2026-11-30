/*
 * t_port_side_question_request.c — Oracle harness for
 * has_server_side_tools of agent/side_question_request.py. Emits
 * {"in":<ap kwargs json>,"ret":bool} so the oracle replays the live Python on
 * the exact same input. (sq_runtime_key is an agent-object->tuple shape that
 * does not oracle against the flat-field port; left unverified.)
 */
#include "port_side_question_request.h"

#include <stdio.h>

static void jstr(const char *s)
{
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
            else fputc((char)*p, stdout); break;
        }
    }
    fputc('"', stdout);
}

int main(void)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);

    static const char *const kwargs[] = {
        "{}",
        "{\"tools\":[{\"type\":\"function\",\"name\":\"read_file\"}]}",
        "{\"tools\":[{\"type\":\"web_search\"}]}",
        "{\"tools\":[{\"name\":\"no_type\"},{\"type\":\"custom\"}]}",
        "{\"tools\":\"nope\"}",
        "{\"web_search_options\":{}}",
        "{\"extra_body\":{\"web_search_options\":null}}",
        "{\"extra_body\":{\"tools\":[{\"type\":\"code_interpreter\"}]}}",
        "{\"plugins\":[{\"id\":\"pareto-router\"}]}",
        "{\"plugins\":[{\"id\":\"web\"}]}",
        "{\"plugins\":[\"bare-string\"]}",
        "{\"plugins\":[]}",
        "{\"extra_body\":{\"plugins\":[{\"id\":\"pareto-router\"},{\"id\":\"web\"}]}}",
        "{\"extra_body\":\"not-an-object\"}",
        "{\"tools\":[7,null,{\"type\":\"function\"}]}",
    };
    for (size_t i = 0; i < sizeof(kwargs) / sizeof(kwargs[0]); i++) {
        printf("{\"in\":");
        jstr(kwargs[i]);
        printf(",\"ret\":%d}\n", sq_has_server_side_tools(kwargs[i]));
    }
    return 0;
}
