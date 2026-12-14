/* gate: real__hermes_cli_main_py___aux_task_display_name
 *
 * Was a GAP SENTINEL: it returned the literal "_aux_task_display_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is mn_aux_task_display_name (src/hermes_cli/main_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mn_aux_task_display_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_task_display_name");
        char *r = mn_aux_task_display_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_aux_task_display_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
