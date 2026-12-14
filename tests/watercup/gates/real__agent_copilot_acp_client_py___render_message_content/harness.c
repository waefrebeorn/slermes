/* gate: real__agent_copilot_acp_client_py___render_message_content
 *
 * Was a GAP SENTINEL: it returned the literal "_render_message_content" for every input, so the gate read as a gap
 * whatever src/ held. The port is cac_render_message_content (src/agent/copilot_acp_client_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"

extern char * cac_render_message_content(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        /* JSON-quoted fixtures are decoded so \uXXXX escapes survive Windows argv. */
        json_t *hold = NULL;
        if (argv[i][0] == '"') {
            json_t *j = json_parse(argv[i], NULL);
            if (j && j->type == JSON_STRING && j->str_val) { hold = j; argv[i] = (char *)j->str_val; }
            else if (j) json_free(j);
        }
        WCUP_BEGIN("_render_message_content");
        /* "null"/"NULL" are the corpus sentinels for a None value: passing the four letters made the port
         * answer "null" (a string) where live Python answers "" for None. */
        const char *arg = (strcmp(argv[i], "null") == 0 || strcmp(argv[i], "NULL") == 0) ? NULL : argv[i];
        char *r = cac_render_message_content(arg);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_render_message_content");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
