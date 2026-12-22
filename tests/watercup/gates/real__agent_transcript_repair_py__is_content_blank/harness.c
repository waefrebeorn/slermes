/* gate: real__agent_transcript_repair_py__is_content_blank
 * Calls the JSON-in/JSON-out port in src/persistence/session_turns.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *st_is_content_blank_json(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("p3");
        char *r = st_is_content_blank_json(argv[i]);
        WCUP_VALSTR(r ? r : "null");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("p3");
    }
    return 0;
}
