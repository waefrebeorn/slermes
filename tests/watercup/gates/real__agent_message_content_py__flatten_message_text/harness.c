/* gate: real__agent_message_content_py__flatten_message_text
 * Calls the JSON-in/JSON-out port in src/persistence/session_turns.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *st_flatten_message_text_json(const char *arg, const char *sep);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("p2");
        char *r = st_flatten_message_text_json(argv[i], NULL);
        WCUP_VALSTR(r ? r : "null");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("p2");
    }
    return 0;
}
