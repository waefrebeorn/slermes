/* gate: real__gateway_platforms_helpers_py__is_table_row -- new port (src/gateway/platforms/helpers_table.c).
 *
 * Previously REAL_GAP with no callable C: the only lookalikes were static helpers inside other modules
 * (slack/adapter.c and base_chunking.c), neither exported and neither this function.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool gw_is_table_row(const char *line);

static void trace_one(const char *input) {
    WCUP_BEGIN("is_table_row");
    bool r = gw_is_table_row(input);
    WCUP_VALSTR(r ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("is_table_row");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s is_table_row <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
