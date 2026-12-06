/* gate: real__hermes_cli_config_py__detect_install_method
 *
 * Sandbox dir-tree fixtures: root + home subdirs under cwd; modes set
 * stamps/marker files. Pack the method. HOME/.managed drive managed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"

extern const char *config_detect_install_method(const char *root);

static void mk(const char *path) {
    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/' || *p == '\\') { *p = '\0'; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
}

static void wf(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(content, 1, strlen(content), f); fclose(f); }
}

static void set_mode(const char *mode) {
    /* fixtures share one sandbox: clear the previous fixture's files */
    remove("rootdir/.install_method");
    remove("homedir/.install_method");
    remove("homedir/.managed");
    remove("rootdir/.git");
    _rmdir("rootdir/.git");
    unsetenv("HERMES_MANAGED");
    setenv("HERMES_HOME", "homedir", 1);
    mk("rootdir/hermes_agent");
    mk("homedir");
    if (strcmp(mode, "rootstamp") == 0) wf("rootdir/.install_method", "docker");
    else if (strcmp(mode, "rootstamp-bogus") == 0) wf("rootdir/.install_method", "bogus");
    else if (strcmp(mode, "homestamp-git") == 0) wf("homedir/.install_method", "git");
    else if (strcmp(mode, "homestamp-docker") == 0) wf("homedir/.install_method", "docker");
    else if (strcmp(mode, "managed-env") == 0) setenv("HERMES_MANAGED", "NixOS", 1);
    else if (strcmp(mode, "managed-marker") == 0) wf("homedir/.managed", "home-manager");
    else if (strcmp(mode, "gitdir") == 0) mk("rootdir/.git");
    else if (strcmp(mode, "gitfile") == 0) wf("rootdir/.git", "gitdir: ../.git/worktrees/x");
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("detect_install_method");
        set_mode(argv[i]);
        const char *res = config_detect_install_method("rootdir");
        WCUP_VALSTR(res ? res : "NULL");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("detect_install_method");
    }
    return 0;
}
