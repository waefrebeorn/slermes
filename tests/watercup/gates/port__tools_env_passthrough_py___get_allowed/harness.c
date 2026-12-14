/* gate: port__tools_env_passthrough_py___get_allowed.
 *
 * Was a GAP sentinel: it returned the literal "_get_allowed" for every input while the port existed
 * (cli_tools_env_passthrough__get_allowed in src/tools/env_passthrough.c), so the gate reported constant
 * divergence whatever the port did. It now calls the port and renders the allowlist the way the twin does:
 * names sorted and newline-joined, empty set as "".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern void cli_tools_env_passthrough__get_allowed(char ***out, int *out_count);

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _get_allowed <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char **items = NULL;
        int n = 0;
        cli_tools_env_passthrough__get_allowed(&items, &n);

        char buf[4096];
        buf[0] = '\0';
        if (n > 0 && items) {
            qsort(items, (size_t)n, sizeof(char *), cmp_str);
            size_t used = 0;
            for (int k = 0; k < n; k++) {
                const char *s = items[k] ? items[k] : "";
                size_t len = strlen(s);
                if (used + len + 2 >= sizeof buf) break;
                if (used) buf[used++] = '\n';
                memcpy(buf + used, s, len);
                used += len;
                buf[used] = '\0';
            }
        }

        WCUP_BEGIN("_get_allowed");
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_allowed");
    }
    return 0;
}
