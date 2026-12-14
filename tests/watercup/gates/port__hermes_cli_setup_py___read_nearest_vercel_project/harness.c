/* gate: port__hermes_cli_setup_py___read_nearest_vercel_project
 *
 * Was a GAP SENTINEL: it returned the literal "_read_nearest_vercel_project" for every input, so the gate read as a gap
 * whatever src/ held. The port is read_nearest_vercel_project (src/hermes_cli/setup_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * read_nearest_vercel_project(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_nearest_vercel_project");
        char *r = read_nearest_vercel_project(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_nearest_vercel_project");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
