/* gate: real__tools_vision_tools_py___validate_image_url
 *
 * Was a GAP SENTINEL: it returned the literal "_validate_image_url" for every input, so the gate read as a gap
 * whatever src/ held. The port is vision_validate_image_url (src/tools/vision_tools.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool vision_validate_image_url(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_image_url");
        bool r = vision_validate_image_url(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_validate_image_url");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
