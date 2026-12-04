/* gate: real__agent_model_metadata_py__is_grok_46_family
 *
 * WIRED TO THE PORT. Port: src/agent/port_model_metadata.c::mm_is_grok_46_family.
 * Python: (model or "").strip().lower().replace("_", "-").rsplit("/", 1)[-1], then
 * name == "grok-4.6" or name.startswith("grok-4.6-") -- the dash matters: "grok-4.6mini"
 * is NOT the family, and "grok-4.6.1" is not either.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int mm_is_grok_46_family(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness is_grok_46_family <model>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_grok_46_family");
        int r = mm_is_grok_46_family(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("is_grok_46_family");
    }
    return 0;
}
