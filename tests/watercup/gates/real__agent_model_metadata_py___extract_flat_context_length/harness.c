/* gate: real__agent_model_metadata_py___extract_flat_context_length
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/port_model_metadata.c::mm_extract_flat_context_length.
 *
 * Python reads ONLY top-level keys, in _CONTEXT_LENGTH_KEYS order, and takes the
 * first that _coerce_reasonable_int accepts (bool rejected, numbers truncated,
 * strings stripped with commas removed, then 1024..10_000_000 inclusive).
 * A nested "context_length" must NOT leak, and "max_tokens" is not a window key.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern int mm_extract_flat_context_length(const json_t *payload, long long *out);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _extract_flat_context_length <payload-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_flat_context_length");
        json_t *payload = json_parse(argv[i], NULL);
        long long out = 0;
        int got = mm_extract_flat_context_length(payload, &out);
        if (payload) json_free(payload);
        char txt[32];
        if (got) snprintf(txt, sizeof txt, "%lld", out);
        else snprintf(txt, sizeof txt, "null");
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_extract_flat_context_length");
    }
    return 0;
}
