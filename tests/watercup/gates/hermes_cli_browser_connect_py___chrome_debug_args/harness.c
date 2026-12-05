/* gate: hermes_cli_browser_connect_py___chrome_debug_args
 *
 * Measures the VALUE the reference returns, not stdout. The previous harness called a print-only
 * PoP and folded the function's `int` return (always 0), so every fixture produced one cup and the
 * gate was reported PORT BLIND while the port was simply unmeasurable.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *bcd_chrome_debug_args(long port);
extern void hermes_get_home(char *buf, size_t sz);

/* The Hermes home prefix is an environment fact (runner sandbox vs normal shell vs the port's own
 * SLERMES home), not behaviour: both sides normalise it to <HOME>. */
static void home_norm(char *s) {
    char home[1024]; hermes_get_home(home, sizeof home);
    size_t hl = strlen(home);
    if (!hl) return;
    /* The cup is a Python repr, so the home appears with DOUBLED backslashes inside it --
     * replacing the raw form alone never matched and every case kept the absolute install path. */
    char esc[2100]; size_t e = 0;
    for (size_t i = 0; i < hl && e + 3 < sizeof esc; i++) {
        if (home[i] == '\\' || home[i] == '\'') esc[e++] = '\\';
        esc[e++] = home[i];
    }
    esc[e] = '\0';
    const char *forms[2] = { home, esc };
    for (int f = 0; f < 2; f++) {
        const char *needle = forms[f];
        size_t nl = strlen(needle);
        if (!nl) continue;
        char *hit;
        while ((hit = strstr(s, needle)) != NULL) {
            size_t tail = strlen(hit + nl);
            memmove(hit + 6, hit + nl, tail + 1);
            memcpy(hit, "<HOME>", 6);
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <arg>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_browser_connect_u_chrome_debug_args");
        char *r = bcd_chrome_debug_args((long)strtol(argv[i], NULL, 10));
        char line[4096];
        snprintf(line, sizeof line, "p=%s;args=%s", argv[i], r ? r : "<null>");
        home_norm(line);
        WCUP_VALSTR(line);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_browser_connect_u_chrome_debug_args");
    }
    return 0;
}
