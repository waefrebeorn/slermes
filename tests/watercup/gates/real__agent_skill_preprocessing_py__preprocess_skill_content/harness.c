/* gate: real__agent_skill_preprocessing_py__preprocess_skill_content
 *
 * Was a GAP SENTINEL: it returned the literal "preprocess_skill_content" for every input, so the gate read as a gap
 * whatever src/ held. The port is skp_preprocess_skill_content (src/agent/skill_preprocessing_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skp_preprocess_skill_content(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("preprocess_skill_content");
        char *r = skp_preprocess_skill_content(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("preprocess_skill_content");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
