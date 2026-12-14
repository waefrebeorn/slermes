/* gate: real__tools_feishu_drive_tool_py___handle_list_comments
 *
 * Was a GAP SENTINEL: it returned the literal "_handle_list_comments" for every input, so the gate read as a gap
 * whatever src/ held. The port is fdt_handle_list_comments (src/tools/feishu_drive_tool_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fdt_handle_list_comments(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_handle_list_comments");
        char *r = fdt_handle_list_comments(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_handle_list_comments");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
