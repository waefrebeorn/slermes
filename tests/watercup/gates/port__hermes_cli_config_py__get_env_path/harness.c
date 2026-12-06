/* gate: port__hermes_cli_config_py__get_env_path
 *
 * Fixtures are env modes; both sides set the same envs then pack the
 * resolved .env path with backslashes normalized to '/'.
 * Modes: rel, dot, dotsub, var, pct, tilde, default, suffix, blank.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "watercup.h"

extern void config_get_env_path(char *out, size_t out_sz);

static void set_mode(const char *mode) {
    unsetenv("HERMES_HOME");
    unsetenv("HERMES_DATA_DIR_SUFFIX");
    unsetenv("LOCALAPPDATA");
    setenv("WC_HOME_VAR", "wcv", 1);
    if (strcmp(mode, "rel") == 0) setenv("HERMES_HOME", "wc_home_rel", 1);
    else if (strcmp(mode, "dot") == 0) setenv("HERMES_HOME", ".", 1);
    else if (strcmp(mode, "dotsub") == 0) setenv("HERMES_HOME", "./sub", 1);
    else if (strcmp(mode, "var") == 0) setenv("HERMES_HOME", "$WC_HOME_VAR/sub", 1);
    else if (strcmp(mode, "pct") == 0) setenv("HERMES_HOME", "%WC_HOME_VAR%/sub", 1);
    else if (strcmp(mode, "tilde") == 0) setenv("HERMES_HOME", "~/wc_tilde", 1);
    else if (strcmp(mode, "default") == 0) setenv("LOCALAPPDATA", "wc_localappdata", 1);
    else if (strcmp(mode, "suffix") == 0) {
        setenv("LOCALAPPDATA", "wc_localappdata", 1);
        setenv("HERMES_DATA_DIR_SUFFIX", "_test", 1);
    }
    else if (strcmp(mode, "blank") == 0) {
        setenv("HERMES_HOME", "  ", 1);
        setenv("LOCALAPPDATA", "wc_localappdata", 1);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_env_path <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_env_path");
        set_mode(argv[i]);
        char out[4096];
        config_get_env_path(out, sizeof(out));
        for (char *p = out; *p; p++) if (*p == '\\') *p = '/';
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_env_path");
    }
    return 0;
}
