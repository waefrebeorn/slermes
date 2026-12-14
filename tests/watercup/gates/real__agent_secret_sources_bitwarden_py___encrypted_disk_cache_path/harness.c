/* gate: real__agent_secret_sources_bitwarden_py___encrypted_disk_cache_path
 *
 * Was a GAP SENTINEL: it returned the literal "_encrypted_disk_cache_path" for every input, so the gate read as a gap
 * whatever src/ held. The port is bw_encrypted_disk_cache_path (src/agent/secret_sources_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bw_encrypted_disk_cache_path(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_encrypted_disk_cache_path");
        char *r = bw_encrypted_disk_cache_path(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_encrypted_disk_cache_path");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
