/* gate: real__tools_mcp_schema_cache_py___cache_path
 * Wired harness (was a GAP sentinel claiming no port exists;
 * mcp_cache_path in src/tools/mcp_schema_cache.c does, and
 * the fn lives in tools/mcp/schema_cache.py). Sets a fixed
 * temp home in SLERMES_HOME/HERMES_HOME, calls the port,
 * renders the path with the home normalized to <HOME>.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *mcp_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _cache_path <input>...\n", argv[0]); return 2; }
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_cp_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cache_path");
        char *result = mcp_cache_path();
        char pack[1200];
        /* Render the port's actual path with the home prefix
         * normalized to <HOME> (the twin does the same). */
        if (result && strncmp(result, home, strlen(home)) == 0)
            snprintf(pack, sizeof(pack), "<HOME>%s", result + strlen(home));
        else
            snprintf(pack, sizeof(pack), "%s", result ? result : "");
        free(result);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cache_path");
    }
    return 0;
}
