/* gate: port__hermes_cli_config_py___chown_to_hermes_uid
 *
 * LIVE (hermes_constants._chown_to_hermes_uid, re-exported by config):
 * on win32 _resolve_hermes_uid_gid returns (None, None) and the fn is a
 * no-op; the C port mirrors the #ifdef _WIN32 short-circuit. The chown
 * syscall path is therefore unmeasurable on this Windows host; what IS
 * cupped is the no-op contract: the target's existence is unchanged.
 * Fixtures: "exists" (dest.bin created) / "missing".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"

extern void config_py_chown_to_hermes_uid(const char *path);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _chown_to_hermes_uid <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_chown_to_hermes_uid");
        int want_exists = (strcmp(argv[i], "exists") == 0);
        remove("dest.bin");
        if (want_exists) {
            FILE *f = fopen("dest.bin", "wb");
            if (f) { fwrite("x", 1, 1, f); fclose(f); }
        }
        config_py_chown_to_hermes_uid("dest.bin");
        struct stat st;
        int exists = (stat("dest.bin", &st) == 0) ? 1 : 0;
        char pack[64];
        snprintf(pack, sizeof(pack), "exists:%d", exists);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_chown_to_hermes_uid");
    }
    return 0;
}
