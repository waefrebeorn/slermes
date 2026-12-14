/* gate: real__agent_markdown_tables_py___render_vertical
 *
 * Was a GAP SENTINEL: it returned the literal "_render_vertical" for every input, so the gate read as a gap
 * whatever src/ held. The port is mdt_render_vertical (src/agent/markdown_tables_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mdt_render_vertical(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_render_vertical");
        char *r = mdt_render_vertical(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_render_vertical");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
