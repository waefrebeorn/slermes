/* gate: real__agent_image_gen_provider_py__normalize_reference_images
 *
 * Was a GAP SENTINEL: it returned the literal "normalize_reference_images" for every input, so the gate read as a gap
 * whatever src/ held. The port is igp_normalize_reference_images (src/agent/image_gen_provider_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * igp_normalize_reference_images(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_reference_images");
        char *r = igp_normalize_reference_images(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("normalize_reference_images");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
