/* gate: real__hermes_cli_config_py__format_managed_message
 * Fixtures "ACTION|SYSTEM" ("-" = NULL). Pack the message. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cfg_format_managed_message(const char *action, const char *managed_system);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_managed_message");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *action = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        const char *sys = bar ? bar + 1 : "-";
        const char *actp = strcmp(action, "-") == 0 ? NULL : action;
        const char *sysp = strcmp(sys, "-") == 0 ? NULL : sys;
        char *res = cfg_format_managed_message(actp, sysp);
        WCUP_VALSTR(res ? res : "NULL");
        free(res); free(action);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("format_managed_message");
    }
    return 0;
}
