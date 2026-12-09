/* gate: port__hermes_cli_dashboard_auth_cookies_py___resolved_name — traced copy of dash_resolved_name (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void dash_resolved_name(const char *bare, int use_https, const char *prefix,
                         char *out, size_t out_cap);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s dash_resolved_name <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("dash_resolved_name");
        /* Model the twin walker's parameter crossing: fixture i
         * supplies bare=inputs[i], use_https=inputs[i+1],
         * prefix=inputs[i+2] (mod n). */
        int idx = i - 2;
        int n_in = argc - 2;
        const char *https_txt = argv[2 + (idx + 1) % (n_in > 0 ? n_in : 1)];
        const char *prefix = argv[2 + (idx + 2) % (n_in > 0 ? n_in : 1)];
        int use_https = (strcmp(https_txt, "true") == 0) || (strcmp(https_txt, "True") == 0) ||
                        (strtol(https_txt, NULL, 10) != 0);
        char out[512];
        dash_resolved_name(argv[i], use_https, prefix, out, sizeof(out));
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("dash_resolved_name");
    }
    return 0;
}
