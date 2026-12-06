/* gate: port__hermes_cli_config_py__config_command
 *
 * Fixtures are "SUB|HANDLER|RAISE" (HANDLER 0/1, RAISE "-" = none).
 * Pack "<exit>|<stdout>|<stderr>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int config_command_dispatch(const char *subcmd, int handler_present,
                                   const char *raise_msg,
                                   char *out, size_t out_sz, char *err, size_t err_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s config_command <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("config_command");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *sub = strndup(fix, (size_t)(b1 - fix));
            int handler = (b2 > b1 + 1 && b1[1] == '1');
            const char *raise = b2 + 1;
            const char *raise_msg = (strcmp(raise, "-") == 0) ? NULL : raise;
            const char *subp = (strcmp(sub, "NONE") == 0) ? NULL : sub;
            char *out = (char *)calloc(1, 4096);
            char *err = (char *)calloc(1, 4096);
            int rc = config_command_dispatch(subp, handler, raise_msg, out, 4096, err, 4096);
            snprintf(pack, sizeof(pack), "%d|%s|%s", rc, out, err);
            free(out); free(err); free(sub);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("config_command");
    }
    return 0;
}
