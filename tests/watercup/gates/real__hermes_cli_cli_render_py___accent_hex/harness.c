/* gate: real__hermes_cli_cli_render_py___accent_hex
 * links the REAL C port: src/hermes_cli/helpers2.c::cl2_accent_hex, which delegates to
 * src/cli/cli_gaps_2026_08_25.c::_accent_hex (skin_default() + a "ui_accent" lookup).
 *   (was `return strdup("#FFBF00")` -- the fallback only -- before this gate.)
 * LIVE twin: hermes_cli/cli_render.py::_accent_hex
 *
 * The C skin engine's active skin is the default one, so the observable here is the default skin's accent.
 * Cup: the accent hex string.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

char *cl2_accent_hex(void);

int main(int argc, char **argv) {
    (void)argv;
    if (argc < 2) return 2;
    WCUP_BEGIN("_accent_hex");
    char *r = cl2_accent_hex();
    WCUP_VALSTR(r ? r : "");
    if (r) free(r);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_accent_hex");
    return 0;
}
