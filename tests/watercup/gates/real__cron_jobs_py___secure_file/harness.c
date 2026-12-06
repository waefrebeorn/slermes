/* gate: _secure_file -- readonly-bit fixtures; pack w/r/missing like config secure gates */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"
extern void cronjobs_secure_file(const char *path);
static void setup(const char *mode) {
    struct stat st;
    chmod("target", 0777);
    remove("target");
    _rmdir("target");
    if (strcmp(mode, "missing") == 0) return;
    mkdir("target", 0755);
    chmod("target", 0555); /* readonly-ish on win32 (write bit cleared) */
}
static void set_envs(const char *mode) {
    unsetenv("HERMES_MANAGED");
    unsetenv("HERMES_SKIP_CHMOD");
    unsetenv("HERMES_CONTAINER");
    unsetenv("HERMES_HOME_MODE");
    setenv("HERMES_HOME", ".", 1);
    if (strcmp(mode, "managed") == 0) setenv("HERMES_MANAGED", "nixos", 1);
    else if (strcmp(mode, "skip") == 0) setenv("HERMES_SKIP_CHMOD", "1", 1);
    else if (strcmp(mode, "mode777") == 0) setenv("HERMES_HOME_MODE", "777", 1);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_secure_file");
        setup(argv[i]);
        set_envs(argv[i]);
        cronjobs_secure_file("target");
        struct stat st;
        char pack[32];
        if (stat("target", &st) != 0) snprintf(pack, sizeof(pack), "missing");
        else snprintf(pack, sizeof(pack), "%s", (st.st_mode & S_IWRITE) ? "w" : "r");
        WCUP_VALSTR(pack);
        chmod("target", 0777);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_secure_file");
    }
    return 0;
}
