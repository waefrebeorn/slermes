/* gate: _detect_default_linux (pure part: the table scan over `xdg-settings` output)
 *
 * The port's stub returned "google-chrome" for every machine. The reference lowers and strips the
 * xdg output, then checks CHANNEL fragments FIRST (google-chrome-beta contains google-chrome) and maps
 * the rest in order, with brave-origin before brave for the same reason.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *bcd_detect_default_linux(const char *xdg_out);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <xdg-output>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("detect_default_linux");
        char *r = bcd_detect_default_linux(argv[i]);
        WCUP_VALSTR(r ? r : "<none>");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("detect_default_linux");
    }
    return 0;
}
