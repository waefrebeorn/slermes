/* gate: port__hermes_cli_win_pty_bridge_py__resize — GAP sentinel for hermes_cli/win_pty_bridge.py:resize */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "watercup.h"

int wpb_resize(bool closed, unsigned short cols, unsigned short rows);

static int to_bool(const char *s) {
    char t[64];
    strncpy(t, s, sizeof t - 1); t[sizeof t - 1] = 0;
    for (char *p = t; *p; p++) *p = (char)tolower((unsigned char)*p);
    if (!strcmp(t, "true")) return 1;
    if (!strcmp(t, "false")) return 0;
    return atoi(s) != 0;
}

static void trace_one(const char *input) {
    WCUP_BEGIN("resize");
    bool closed = to_bool(input) != 0;
    int cols = atoi(input);
    int rows = atoi(input);
    int result = wpb_resize(closed, (unsigned short)cols, (unsigned short)rows);
    char buf[32];
    snprintf(buf, sizeof buf, "%d", result);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("resize");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s resize <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
