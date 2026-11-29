/* gate: real__gateway_platforms_api_server_py___content_has_visible_payload -- real port.
 *
 * The port lives in its own file (src/gateway/platforms/content_payload.c) so this harness can call the SAME code
 * the adapter calls. Inputs are the serialised shapes the adapter sees: plain text, whitespace, and JSON arrays of
 * parts. Previously a GAP sentinel, while the adapter carried a wrong implementation that returned "non-empty".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool apicp_content_has_visible_payload(const char *content);

static void trace_one(const char *input) {
    WCUP_BEGIN("_content_has_visible_payload");
    bool r = apicp_content_has_visible_payload(input);
    WCUP_VALSTR(r ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_content_has_visible_payload");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _content_has_visible_payload <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
