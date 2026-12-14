/* gate: port__tools_fal_common_py___normalize_fal_queue_url_format
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_fal_queue_url_format" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_tools_fal_common__normalize_fal_queue_url_format (src/tools/fal_common.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cli_tools_fal_common__normalize_fal_queue_url_format(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_fal_queue_url_format");
        char *r = cli_tools_fal_common__normalize_fal_queue_url_format(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_fal_queue_url_format");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
