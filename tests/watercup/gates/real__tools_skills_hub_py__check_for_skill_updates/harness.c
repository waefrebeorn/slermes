/* gate: real__tools_skills_hub_py__check_for_skill_updates
 *
 * Was a GAP SENTINEL: it returned the literal "check_for_skill_updates" for every input, so the gate read as a gap
 * whatever src/ held. The port is skills_hub_check_updates (src/skills_hub.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool skills_hub_check_updates(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("check_for_skill_updates");
        bool r = skills_hub_check_updates(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("check_for_skill_updates");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
