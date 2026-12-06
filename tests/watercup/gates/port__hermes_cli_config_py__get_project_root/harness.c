/* gate: port__hermes_cli_config_py__get_project_root
 *
 * Fixtures are dir-tree modes built under the cwd: flat, nested, none,
 * deep3. Pack: result with the cwd prefix rewritten to "<ROOT>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"

extern void config_get_project_root(const char *pkg_dir, char *out, size_t out_sz);

static void mk(const char *path) {
    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/' || *p == '\\') { *p = '\0'; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
}

static void build(const char *mode) {
    if (strcmp(mode, "flat") == 0) {
        mk("hermes_agent/compat");
        mk("pkg");
    } else if (strcmp(mode, "nested") == 0) {
        mk("hermes_agent/compat");
        mk("mid/pkg");
    } else if (strcmp(mode, "none") == 0) {
        mk("pkg");
    } else if (strcmp(mode, "deep3") == 0) {
        mk("hermes_agent/compat");
        mk("a/b/pkg");
    }
}

static const char *anchor_of(const char *mode) {
    if (strcmp(mode, "nested") == 0) return "mid/pkg";
    if (strcmp(mode, "deep3") == 0) return "a/b/pkg";
    return "pkg";
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_project_root <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_project_root");
        char cwd[4096];
        if (!_getcwd(cwd, sizeof(cwd))) { cwd[0] = '\0'; }
        build(argv[i]);
        char out[4096];
        config_get_project_root(anchor_of(argv[i]), out, sizeof(out));
        for (char *p = out; *p; p++) if (*p == '\\') *p = '/';
        for (char *p = cwd; *p; p++) if (*p == '\\') *p = '/';
        char pack[8192];
        size_t cl = strlen(cwd);
        if (cl && strncmp(out, cwd, cl) == 0) snprintf(pack, sizeof(pack), "<ROOT>%s", out + cl);
        else snprintf(pack, sizeof(pack), "%s", out);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_project_root");
    }
    return 0;
}
