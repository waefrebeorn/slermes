/* gate: real__agent_model_metadata_py___estimate_tools_tokens_rough
 *
 * WIRED TO THE PORT (was a gap sentinel over prose arguments like
 * "3\t1\tresult (chars/4, bounded cache)" -- it never touched the estimate).
 *
 * Python takes a LIST OF TOOL DICTS; the gate passes the JSON text of that list and the
 * C parses it, so both sides get the same question. The estimate is
 * sum(len(name) + len(description) + len(compact JSON of parameters)) / 4, and len() in
 * Python counts CHARACTERS -- a Cyrillic fixture proves the C counts codepoints, not
 * UTF-8 bytes.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int mm_estimate_tools_tokens_rough_json(const char *tools_json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _estimate_tools_tokens_rough <tools-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_estimate_tools_tokens_rough");
        int r = mm_estimate_tools_tokens_rough_json(argv[i]);
        char txt[32];
        snprintf(txt, sizeof txt, "%d", r);
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_estimate_tools_tokens_rough");
    }
    return 0;
}
