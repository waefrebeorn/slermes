/* gate: port__agent_display_py__set_friendly_tool_labels — GAP sentinel for set_friendly_tool_labels */
/* The port exists: cli_agent_display__set_friendly_tool_labels(int) plus the
 * getter beside it, in src/hermes_cli/display_tool_preview.c.
 *
 * A setter returns void, so comparing its return value can only ever say "None"
 * against "void" -- the cup measured the signature, not the behaviour. The state it
 * sets is the contract: call the setter, read the flag back. The twin does the same
 * with agent/display.py's module global. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

void cli_agent_display__set_friendly_tool_labels(int enabled);
int  cli_agent_display__get_friendly_tool_labels(void);

static void trace_one(const char *input) {
    int enabled = (int)strtod(input, NULL);
    WCUP_BEGIN("set_friendly_tool_labels");
    cli_agent_display__set_friendly_tool_labels(enabled);
    int state = cli_agent_display__get_friendly_tool_labels();
    char buf[16];
    snprintf(buf, sizeof buf, "%d", state ? 1 : 0);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("set_friendly_tool_labels");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s set_friendly_tool_labels <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
