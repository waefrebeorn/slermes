/* gate: real__agent_model_metadata_py__parse_context_limit_from_error
 *
 * WIRED TO THE PORT (was a gap sentinel; the C body was a keyword-window scan whose
 * own header admitted 7/10 against live Python).
 *
 * Now one row per Python regex, in Python's ORDER, run through lib/libregex
 * (POSIX ERE, so (?:...) becomes ( and each row records WHICH group holds the number).
 * The first pattern that matches AND yields 1024..10_000_000 wins; a match outside
 * that range falls through to the next pattern. The output-cap guard runs first.
 *
 * Fixtures cover every row: max_model_len, "maximum model length", the generic
 * max/limit row (which is what rescues "limit of 65536 tokens exceeded" and
 * "Requested 40000 tokens, limit 32768"), context length, "> N max", "N maximum",
 * Gemini "supports up to", the output-cap guard, a 3-digit window (too short to
 * match \d{4,}) and an empty message.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int parse_context_limit_from_error(const char *error_msg);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness parse_context_limit_from_error <error_msg>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_context_limit_from_error");
        int r = parse_context_limit_from_error(argv[i]);
        char txt[32];
        if (r < 0) snprintf(txt, sizeof txt, "null"); else snprintf(txt, sizeof txt, "%d", r);
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("parse_context_limit_from_error");
    }
    return 0;
}
