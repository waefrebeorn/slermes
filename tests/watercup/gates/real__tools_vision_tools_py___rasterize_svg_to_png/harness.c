/* gate: real__tools_vision_tools_py___rasterize_svg_to_png
 *
 * Was a GAP SENTINEL: it returned the literal "_rasterize_svg_to_png" for every input, so the gate read as a gap
 * whatever src/ held. The port is vision_rasterize_svg_to_png (src/tools/vision_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * vision_rasterize_svg_to_png(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_rasterize_svg_to_png");
        char *r = vision_rasterize_svg_to_png(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_rasterize_svg_to_png");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
