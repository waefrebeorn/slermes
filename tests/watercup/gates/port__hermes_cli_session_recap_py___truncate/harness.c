/* gate: port__hermes_cli_session_recap_py___truncate — traced copy of session_truncate (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void session_truncate(const char *text, int limit, char *out, size_t out_cap);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s session_truncate <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("session_truncate");
        /* Walker crossing: text=inputs[i], limit=inputs[i+1]. */
        int idx = i - 2;
        int n_in = argc - 2;
        const char *lim_txt = argv[2 + (idx + 1) % (n_in > 0 ? n_in : 1)];
        char out[8192];
        session_truncate(argv[i], (int)strtol(lim_txt, NULL, 10), out, sizeof(out));
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("session_truncate");
    }
    return 0;
}
