/* gate: real__hermes_cli_config_py___redirect_platform_display_key
 * Pack "<key>|<note>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern void config_redirect_platform_display_key(const char *key, char *out_key, size_t ksz, char *out_note, size_t nsz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redirect_platform_display_key");
        char key[1024], note[1024];
        config_redirect_platform_display_key(argv[i], key, sizeof(key), note, sizeof(note));
        char pack[2200];
        snprintf(pack, sizeof(pack), "%s|%s", key, note);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_redirect_platform_display_key");
    }
    return 0;
}
