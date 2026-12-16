/* gate: port__cli_py___print_user_message_preview — GAP sentinel for _print_user_message_preview */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "cli_hermes_cli.h"

int hcli_print_user_message_preview(hcli_t *self, const char *text);

static void trace_one(const char *input) {
    WCUP_BEGIN("_print_user_message_preview");
    hcli_print_user_message_preview(NULL, input);
    WCUP_VALSTR("void");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_print_user_message_preview");
}
