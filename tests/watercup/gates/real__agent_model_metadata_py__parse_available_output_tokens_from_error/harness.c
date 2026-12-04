/* gate: real__agent_model_metadata_py__parse_available_output_tokens_from_error
 *
 * WIRED TO THE PORT (was a gap sentinel over five junk inputs: "hello", "world", "").
 *
 * One output-cap budget, six sources, in Python's order: the nine direct-cap patterns,
 * the OpenRouter/Nous parenthetical, the OpenAI-style split, LM Studio's
 * characters->tokens estimate, SGLang's explicit window+input, and vLLM's "at least"
 * halving rule. The phrase-GROUP gate runs first, so a message has to look like an
 * output-cap error before any pattern is even tried.
 *
 * Fixtures cover every branch, plus two that must NOT fire (a plain connection error
 * and "requested N output tokens" on its own, which is not an output-cap complaint).
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int parse_available_output_tokens_from_error(const char *error_msg);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness parse_available_output_tokens_from_error <error_msg>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_available_output_tokens_from_error");
        int r = parse_available_output_tokens_from_error(argv[i]);
        char txt[32];
        if (r < 0) snprintf(txt, sizeof txt, "null"); else snprintf(txt, sizeof txt, "%d", r);
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("parse_available_output_tokens_from_error");
    }
    return 0;
}
