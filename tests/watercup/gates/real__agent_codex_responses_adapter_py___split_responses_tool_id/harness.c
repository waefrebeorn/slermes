/* gate: _split_responses_tool_id -> real port crx_split_responses_tool_id.
 *
 * Fixtures arrive JSON-encoded ("abc\f" is the 8-character text `"abc\f"`), so the harness has to parse
 * them the way the twin does. It used to pass argv[i] straight through, which compared the port's answer
 * for a literal backslash-f against Python's answer for a form feed -- two of the twenty fixtures failed
 * on that alone.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *crx_split_responses_tool_id(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        json_t *hold = NULL;
        const char *arg = argv[i];
        json_t *j = json_parse(argv[i], NULL);
        if (j && j->type == JSON_STRING) {
            hold = j;
            arg = json_node_get_string(j);
        } else if (j) {
            json_free(j);
        }
        if (arg && strcmp(arg, "NULL") == 0) arg = NULL;
        WCUP_BEGIN("_split_responses_tool_id");
        char *r = crx_split_responses_tool_id(arg);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_split_responses_tool_id");
        if (r) free(r);
        if (hold) json_free(hold);
    }
    return 0;
}
