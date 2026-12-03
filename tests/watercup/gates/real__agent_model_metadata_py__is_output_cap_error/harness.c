/* gate: real__agent_model_metadata_py__is_output_cap_error — the output-cap predicate.
 * Fixture: a plain string (the provider's error message).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int mm_cap_is_output_cap_error(const char *error_msg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s is_output_cap_error <message>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_output_cap_error");
        char res[16];
        snprintf(res, sizeof res, "%s", mm_cap_is_output_cap_error(argv[i]) ? "True" : "False");
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_output_cap_error");
    }
    return 0;
}
