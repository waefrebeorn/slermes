/* gate: _has_litellm_token(value, delimiters) -> bool. Fixture: "<value>|<delimiters>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
int agent_runtime_helpers__has_litellm_token(const char *value, const char *delimiters);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char work[1024];
        snprintf(work, sizeof work, "%s", argv[i]);
        char *bar = strchr(work, '|');
        if (bar) *bar = 0;
        const char *value = work;
        const char *delims = bar ? bar + 1 : "";
        WCUP_BEGIN("gate");
        int r = agent_runtime_helpers__has_litellm_token(value, delims);
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
    }
    return 0;
}
