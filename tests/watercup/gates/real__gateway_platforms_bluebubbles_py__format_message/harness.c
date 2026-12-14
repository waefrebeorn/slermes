/* gate: real__gateway_platforms_bluebubbles_py__format_message
 *
 * Was a GAP SENTINEL: it returned the literal "format_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is bb_format_message (src/plugins/platforms/bluebubbles/bluebubbles_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"

extern char * bb_format_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_message");
        /* "null"/"NULL" is the corpus sentinel for a null value: passing the four letters made the
         * port strip the WORD "null" while the twin passed None. */
        json_t *__hold = NULL;
        const char *__raw = (strcmp(argv[i], "null") == 0 || strcmp(argv[i], "NULL") == 0) ? NULL : argv[i];
        if (__raw && __raw[0] == '"') {   /* JSON-quoted fixture: decode it so \uXXXX and escapes survive argv */
            json_t *__j = json_parse(__raw, NULL);
            if (__j && __j->type == JSON_STRING && __j->str_val) { __hold = __j; __raw = __j->str_val; }
            else if (__j) json_free(__j);
        }
        const char *__arg = __raw;
        char *r = bb_format_message(__arg);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("format_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
