/* gate: real__tools_mcp_tool_py__mcp_prefixed_tool_name — calls the real C port
 * mcp_prefixed_tool_name(server, tool) -> "mcp_<server>_<tool>" (src/tools/mcp_tool.c:2487).
 * Input format: "server::tool" (split on the first "::"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *mcp_prefixed_tool_name(const char *server, const char *tool);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s mcp_prefixed_tool_name <server::tool>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mcp_prefixed_tool_name");
        const char *s = argv[i];
        const char *sep = strstr(s, "::");
        if (!sep) { WCUP_VALSTR("ERROR:no-separator"); WCUP_END("mcp_prefixed_tool_name"); continue; }
        char *srv = strndup(s, sep - s);
        const char *tool = sep + 2;
        char *result = mcp_prefixed_tool_name(srv, tool);
        WCUP_VALSTR(result ? result : "");
        free(result);
        free(srv);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("mcp_prefixed_tool_name");
    }
    return 0;
}
