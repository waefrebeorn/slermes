/* gate: real__agent_model_metadata_py___context_length_from_model_payload
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/port_model_metadata.c::mm_context_length_from_model_payload.
 *
 * Python: the flat window keys win; "max_tokens" is a LAST-RESORT fallback (an
 * Anthropic payload carries max_input_tokens = 1M window AND max_tokens = 128k
 * OUTPUT cap), accepted only when isinstance(raw, (int, float)) and int(raw) > 0
 * -- note bool IS an int in Python, so true -> 1 and false -> None; floats
 * truncate toward zero, and a string is rejected.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern int mm_context_length_from_model_payload(const json_t *payload, long long *out);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _context_length_from_model_payload <payload-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_context_length_from_model_payload");
        json_t *payload = json_parse(argv[i], NULL);
        long long out = 0;
        int got = mm_context_length_from_model_payload(payload, &out);
        if (payload) json_free(payload);
        char txt[32];
        if (got) snprintf(txt, sizeof txt, "%lld", out);
        else snprintf(txt, sizeof txt, "null");
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_context_length_from_model_payload");
    }
    return 0;
}
