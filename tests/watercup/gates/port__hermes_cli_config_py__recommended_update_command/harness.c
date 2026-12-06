/* gate: port__hermes_cli_config_py__recommended_update_command
 *
 * Env/file mode fixtures (managed env/marker, root/home stamps, .git).
 * Root and home are both "."; pack the recommended command string.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"

extern void config_recommended_update_command_at(const char *root, char *out, size_t out_sz);

static void write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(content, 1, strlen(content), f); fclose(f); }
}

static void set_mode(const char *mode) {
    remove(".install_method");
    remove(".managed");
    remove(".git");
    unsetenv("HERMES_MANAGED");
    setenv("HERMES_HOME", ".", 1);
    if (strcmp(mode, "managed-nixos") == 0) setenv("HERMES_MANAGED", "nixos", 1);
    else if (strcmp(mode, "managed-true") == 0) setenv("HERMES_MANAGED", "true", 1);
    else if (strcmp(mode, "managed-brew") == 0) setenv("HERMES_MANAGED", "brew", 1);
    else if (strcmp(mode, "managed-marker") == 0) write_file(".managed", "home-manager");
    else if (strcmp(mode, "stamp-docker") == 0) write_file(".install_method", "docker");
    else if (strcmp(mode, "stamp-apt") == 0) write_file(".install_method", "apt\n");
    else if (strcmp(mode, "stamp-bogus") == 0) write_file(".install_method", "bogus");
    else if (strcmp(mode, "stamp-nix") == 0) write_file(".install_method", "nix");
    else if (strcmp(mode, "home-docker") == 0) write_file(".install_method", "docker");
    else if (strcmp(mode, "gitdir") == 0) write_file(".git", "gitdir: ../.git/worktrees/x");
    /* home-git/home-docker share the "." file; home stamp is consulted
     * only when the root stamp misses -- root and home are the same dir
     * here, so a stamp present IS the root stamp. The docker-home-ignore
     * branch needs distinct root/home; see twin (same "." collapse). */
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s recommended_update_command <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("recommended_update_command");
        set_mode(argv[i]);
        char out[4096];
        config_recommended_update_command_at(".", out, sizeof(out));
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("recommended_update_command");
    }
    return 0;
}
