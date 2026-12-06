/* gate: thinking_sound_enabled
 *
 * LIVE reads a module-level config (`_voice_config()`); the C entry takes that config as a json_t* parameter.
 * The twin injects the same dict into the module, so both sides decide from identical input -- otherwise the
 * "fixture" would be the host's real config and the gate would compare this machine with itself.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern bool thinking_sound_enabled(const json_t *voice_cfg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <voice cfg json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *cfg = json_parse(argv[i], NULL);
        WCUP_BEGIN("thinking_sound_enabled");
        bool res = thinking_sound_enabled(cfg);
        WCUP_VALSTR(res ? "1" : "0");
        if (cfg) json_free(cfg);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("thinking_sound_enabled");
    }
    return 0;
}
