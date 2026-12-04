/* gate: real__agent_insights_py__format_terminal
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/insights_ports.c::ins_format_terminal.
 *
 * This one is a byte-exact layout test: the box header centres the period
 * label inside a 60-column frame (padding = 58 - len(label) - 2, split with
 * floor division), every column is padded by CHARACTER width, and the bar chart
 * pads "█" blocks -- which are 3 bytes each in UTF-8 -- so a byte-count pad
 * silently shortens the chart.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *ins_format_terminal(const char *report_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness format_terminal <report-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_terminal");
        char *result = ins_format_terminal(argv[i]);
        WCUP_VALSTR(result ? result : "");
        free(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("format_terminal");
    }
    return 0;
}
