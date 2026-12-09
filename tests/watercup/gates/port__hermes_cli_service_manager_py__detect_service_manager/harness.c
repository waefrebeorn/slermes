/* gate: port__hermes_cli_service_manager_py__detect_service_manager — traced copy of sm_detect_service_manager (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void sm_detect_service_manager(char *out, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s sm_detect_service_manager <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("sm_detect_service_manager");
        char out[256];
        sm_detect_service_manager(out, sizeof(out));
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("sm_detect_service_manager");
    }
    return 0;
}
