/* gate: real__agent_onboarding_py__tool_progress_hint_gateway
 * The port takes no arguments: one cup per fixture (the fixture text is ignored, but the
 * runner still wants one cup per input).
 */
#include <stdio.h>
#include "watercup.h"

extern const char *tool_progress_hint_gateway(void);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        (void)argv[i];
        WCUP_BEGIN("tool_progress_hint_gateway");
        WCUP_VALSTR(tool_progress_hint_gateway());
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("tool_progress_hint_gateway");
    }
    return 0;
}
