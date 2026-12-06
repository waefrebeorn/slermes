/* gate: real__hermes_cli_config_py__get_env_value_prefer_dotenv
 * Fixtures "KEY|ENV|FILE" (ENV "-"=unset, "\\n" in FILE = newline). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

static void unescape_nl(char *s) {
    char *r = s, *w = s;
    while (*r) {
        if (r[0] == '\\' && r[1] == 'n') { *w++ = '\n'; r += 2; }
        else *w++ = *r++;
    }
    *w = '\0';
}

extern char *cfg_get_env_value_prefer_dotenv_core(const char *key, const char *env_val, const char *env_file_contents);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_env_value_prefer_dotenv");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *key = strndup(fix, (size_t)(b1 - fix));
            char *envv = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *contents = strdup(b2 + 1);
            unescape_nl(contents);
            const char *ev = strcmp(envv, "-") == 0 ? NULL : envv;
            char *res = cfg_get_env_value_prefer_dotenv_core(key, ev, contents);
            snprintf(pack, sizeof(pack), "%s", res ? res : "none");
            WCUP_VALSTR(pack);
            free(res); free(key); free(envv); free(contents);
            char cup[32];
            WCUP_FINALIZE(cup, sizeof cup);
            printf("%s\n", cup);
            WCUP_END("get_env_value_prefer_dotenv");
            continue;
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_env_value_prefer_dotenv");
    }
    return 0;
}
