/* gate: real__agent_skill_preprocessing_py__load_skills_config
 *
 * Was a GAP SENTINEL: it returned the literal "load_skills_config" for every input, so the gate read as a gap
 * whatever src/ held. The port is skp_load_skills_config (src/agent/skill_preprocessing_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skp_load_skills_config(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("load_skills_config");
        char *r = skp_load_skills_config(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("load_skills_config");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
