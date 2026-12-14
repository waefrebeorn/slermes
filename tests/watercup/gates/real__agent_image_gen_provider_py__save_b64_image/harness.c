/* gate: real__agent_image_gen_provider_py__save_b64_image
 *
 * Was a GAP SENTINEL: it returned the literal "save_b64_image" for every input, so the gate read as a gap
 * whatever src/ held. The port is igp_save_b64_image (src/agent/image_gen_provider_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * igp_save_b64_image(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("save_b64_image");
        char *r = igp_save_b64_image(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("save_b64_image");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
