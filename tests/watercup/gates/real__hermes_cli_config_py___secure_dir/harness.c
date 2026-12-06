/* gate: real__hermes_cli_config_py___secure_dir
 *
 * Readonly-bit fixtures (the only chmod observable on win32): target
 * dir starts readonly; pack post-call writable state ("w"/"r"/"missing").
 * Modes: ro, mode400, mode777, skip, managed, badmode, missing.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"

extern void config_py_secure_dir(const char *path);

static void set_mode_env(const char *mode) {
    unsetenv("HERMES_HOME_MODE");
    unsetenv("HERMES_SKIP_CHMOD");
    unsetenv("HERMES_CONTAINER");
    unsetenv("HERMES_MANAGED");
    setenv("HERMES_HOME", ".", 1);
    if (strcmp(mode, "mode400") == 0) setenv("HERMES_HOME_MODE", "400", 1);
    else if (strcmp(mode, "mode777") == 0) setenv("HERMES_HOME_MODE", "777", 1);
    else if (strcmp(mode, "badmode") == 0) setenv("HERMES_HOME_MODE", "8", 1);
    else if (strcmp(mode, "skip") == 0) setenv("HERMES_SKIP_CHMOD", "1", 1);
    else if (strcmp(mode, "managed") == 0) setenv("HERMES_MANAGED", "nixos", 1);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _secure_dir <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_secure_dir");
        const char *mode = argv[i];
        remove("target/.keep");
        _rmdir("target");
        chmod("target", 0777);
        _rmdir("target");
        if (strcmp(mode, "missing") != 0) {
            mkdir("target", 0755);
            chmod("target", 0444); /* readonly on win32 */
        }
        set_mode_env(mode);
        config_py_secure_dir("target");
        struct stat st;
        char pack[32];
        if (stat("target", &st) != 0) snprintf(pack, sizeof(pack), "missing");
        else snprintf(pack, sizeof(pack), "%s", (st.st_mode & S_IWRITE) ? "w" : "r");
        WCUP_VALSTR(pack);
        chmod("target", 0777);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_secure_dir");
    }
    return 0;
}
