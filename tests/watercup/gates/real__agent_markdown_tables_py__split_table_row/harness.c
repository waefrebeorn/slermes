/* gate: real__agent_markdown_tables_py__split_table_row
 *
 * Was a GAP SENTINEL: it returned the literal "split_table_row" for every input, so the gate read as a gap
 * whatever src/ held. The port is mdt_split_table_row (src/agent/markdown_tables_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mdt_split_table_row(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("split_table_row");
        char *r = mdt_split_table_row(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("split_table_row");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
