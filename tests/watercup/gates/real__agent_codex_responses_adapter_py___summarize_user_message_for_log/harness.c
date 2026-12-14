/* gate: _summarize_user_message_for_log -> real port crx_summarize_user_message_for_log.
 *
 * Fixtures arrive JSON-encoded ("abc\t" is the 7-character text `"abc\t"`), so the harness has to parse
 * them the way the twin does. Passing argv[i] raw compared the port's answer for a literal backslash-t
 * against Python's answer for a tab, which made every whitespace fixture disagree.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *crx_summarize_user_message_for_log(const char *arg);

static const char *fixture_text(const char *raw, json_t **hold) {
    *hold = NULL;
    if (!raw) return NULL;
    json_t *j = json_parse(raw, NULL);
    if (j && j->type == JSON_STRING && j->str_val) { *hold = j; return j->str_val; }
    if (j) json_free(j);
    return raw;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        json_t *hold = NULL;
        const char *arg = fixture_text(argv[i], &hold);
        if (arg && strcmp(arg, "NULL") == 0) arg = NULL;
        WCUP_BEGIN("_summarize_user_message_for_log");
        char *r = crx_summarize_user_message_for_log(arg);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_summarize_user_message_for_log");
        if (r) free(r);
        if (hold) json_free(hold);
    }
    return 0;
}
