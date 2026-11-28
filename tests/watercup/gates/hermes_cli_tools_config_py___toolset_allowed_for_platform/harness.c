/* gate: toolset_allowed_for_platform(ts_key, platform) -> bool.
 * Fixture form: "<ts_key>|<platform>". python allows every toolset that has no entry in
 * _TOOLSET_PLATFORM_RESTRICTIONS, and the two discord toolsets only on "discord". */
#include <stdio.h>
#include <string.h>
#include "watercup.h"
int tscope_toolset_allowed_for_platform(const char *ts_key, const char *platform);
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    for (int i = 2; i < argc; i++) {
        char work[1024];
        snprintf(work, sizeof work, "%s", argv[i]);
        char *bar = strchr(work, '|');
        if (bar) *bar = 0;
        const char *ts = work;
        const char *plat = bar ? bar + 1 : "";
        WCUP_BEGIN("gate");
        int r = tscope_toolset_allowed_for_platform(ts, plat);
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
    }
    return 0;
}
