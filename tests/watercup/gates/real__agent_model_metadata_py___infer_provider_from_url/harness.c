/* gate: real__agent_model_metadata_py___infer_provider_from_url
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name; the C had
 * no implementation of this function at all).
 * Port: src/agent/model_metadata.c::mm_infer_provider_from_url, on top of
 * src/agent/provider_profile.c::provider_profile_for_host.
 *
 * Order is the whole point:
 *   1. profile_for_host(url, metadata=True) -- profile claims BEAT table rows
 *      (gemini declares generativelanguage.googleapis.com).
 *   2. _URL_TO_PROVIDER in Python's insertion order, matched by
 *      base_url_host_matches (host == domain or host ends with "." + domain), so
 *      "moonshot.ai.evil" and "evil.com/moonshot.ai" must NOT match.
 *   3. host ends with "-aiplatform.googleapis.com" -> "vertex".
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern const char *mm_infer_provider_from_url(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _infer_provider_from_url <base_url>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_infer_provider_from_url");
        const char *r = mm_infer_provider_from_url(argv[i]);
        WCUP_VALSTR(r ? r : "null");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_infer_provider_from_url");
    }
    return 0;
}
