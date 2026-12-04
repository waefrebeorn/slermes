/* gate: real__agent_model_metadata_py___context_cache_key
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/model_metadata.c::mm_context_cache_key.
 * Python: f"{model}@{(base_url or '').rstrip('/')}" -- rstrip slashes only, NO
 * whitespace strip. The old C body printed the key and returned 0, and its
 * slash loop indexed past the string so it never stripped anything. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *mm_context_cache_key(const char *model, const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness mm_context_cache_key <input>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_context_cache_key");
        char out[512] = {0};
        /* fixture: {"model":..., "base_url":...} -- two named args */
        const char *model = "";
        const char *base_url = "";
        char mbuf[256] = {0}, bbuf[512] = {0};
        const char *mp = strstr(argv[i], "\"model\":\"");
        if (mp) { mp += 9; size_t n = strcspn(mp, "\""); if (n >= sizeof mbuf) n = sizeof mbuf - 1; memcpy(mbuf, mp, n); model = mbuf; }
        const char *bp = strstr(argv[i], "\"base_url\":\"");
        if (bp) { bp += 12; size_t n = strcspn(bp, "\""); if (n >= sizeof bbuf) n = sizeof bbuf - 1; memcpy(bbuf, bp, n); base_url = bbuf; }
        char *r = mm_context_cache_key(model, base_url);
        snprintf(out, sizeof out, "%s", r ? r : "");
        free(r);
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_context_cache_key");
    }
    return 0;
}
