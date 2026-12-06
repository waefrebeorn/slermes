/* gate: port__cli_py___should_auto_attach_clipboard_image_on_paste
 *
 * Was a GAP sentinel (gap_sentinel constant) while the real port
 * (w17_clitermina_e2aba1_should_auto_attach_clipboard_image in
 * cli_terminal_input.c) already existed -- a REAL_GAP gate is not
 * evidence the port is absent. Now calls the real symbol.
 * LIVE: return not pasted_text.strip()
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern int w17_clitermina_e2aba1_should_auto_attach_clipboard_image(const char *pasted_text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s w17_clitermina_e2aba1_should_auto_attach_clipboard_image <input>...\n", argv[0]); return 2; }
    int i;
    for (i = 2; i < argc; i++) {
        WCUP_BEGIN("w17_clitermina_e2aba1_should_auto_attach_clipboard_image");
        int result = w17_clitermina_e2aba1_should_auto_attach_clipboard_image(argv[i]);
        WCUP_VALSTR(result ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("w17_clitermina_e2aba1_should_auto_attach_clipboard_image");
    }
    return 0;
}
