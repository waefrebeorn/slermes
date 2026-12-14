/* gate: real__agent_skill_commands_py___extract_single_skill_user_instruction
 *
 * Was a GAP SENTINEL: it returned the literal "_extract_single_skill_user_instruction" for every input, so the gate read as a gap
 * whatever src/ held. The port is extract_single_skill_user_instruction (src/agent/skill_commands.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * extract_single_skill_user_instruction(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_single_skill_user_instruction");
        char *r = extract_single_skill_user_instruction(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_extract_single_skill_user_instruction");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
