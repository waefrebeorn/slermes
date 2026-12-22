/* gate: real__agent_model_metadata_py___tool_name_for_cache
 *
 * Fixture: a JSON tool object. Prints the cache name: function.name wins only when function is a
 * dict carrying a STRING name; every other shape falls back to the top-level name, and a
 * non-dict tool yields "".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern const char *mm_tool_name_for_cache(const json_t *tool);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _tool_name_for_cache <tool-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_tool_name_for_cache");
        json_t *tool = json_parse(argv[i], NULL);
        WCUP_VALSTR(mm_tool_name_for_cache(tool));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(tool);
        WCUP_END("_tool_name_for_cache");
    }
    return 0;
}
