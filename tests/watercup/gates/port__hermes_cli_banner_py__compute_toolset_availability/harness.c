/* gate: port__hermes_cli_banner_py__compute_toolset_availability — traced copy of banner_compute_toolset_availability (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void banner_compute_toolset_availability(const char *enable_toolsets_json,
                                         char *out_json, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s banner_compute_toolset_availability <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("banner_compute_toolset_availability");
    char out[65536];
    out[0] = '\0';
    banner_compute_toolset_availability(argv[i], out, sizeof(out));
    WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("banner_compute_toolset_availability");
    }
    return 0;
}
