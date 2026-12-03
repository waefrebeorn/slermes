/* gate: port__cli_py___battery_status_style
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_battery_status_style" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\cli\cli_helpers2.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cli_battery_status_style(const char *category);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _battery_status_style <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_battery_status_style");
        char *r = cli_battery_status_style(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_battery_status_style");
    }
    return 0;
}
