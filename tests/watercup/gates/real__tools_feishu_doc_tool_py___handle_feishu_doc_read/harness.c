/* gate: real__tools_feishu_doc_tool_py___handle_feishu_doc_read
 *
 * Was a GAP SENTINEL: it returned the literal "_handle_feishu_doc_read" for every input, so the gate read as a gap
 * whatever src/ held. The port is fdt2_handle_feishu_doc_read (src/tools/feishu_doc_tool_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fdt2_handle_feishu_doc_read(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_handle_feishu_doc_read");
        char *r = fdt2_handle_feishu_doc_read(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_handle_feishu_doc_read");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
