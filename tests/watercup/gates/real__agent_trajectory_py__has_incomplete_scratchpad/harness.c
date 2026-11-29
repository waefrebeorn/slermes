/* gate: real__agent_trajectory_py__has_incomplete_scratchpad -- real port (src/agent/trajectory.c).
 * Was a GAP sentinel over an implementation that matches Python line for line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool has_incomplete_scratchpad(const char *content);

static void trace_one(const char *input) {
    WCUP_BEGIN("has_incomplete_scratchpad");
    bool r = has_incomplete_scratchpad(input);
    WCUP_VALSTR(r ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("has_incomplete_scratchpad");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s has_incomplete_scratchpad <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
