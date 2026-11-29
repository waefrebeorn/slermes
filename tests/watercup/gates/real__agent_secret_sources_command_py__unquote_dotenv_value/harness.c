/* gate: real__agent_secret_sources_command_py__unquote_dotenv_value -- real port.
 *
 * The C existed (w20_command_79acbf_unquote_dotenv_value, src/agent/secret_sources/command.c) and measures
 * 16/16 against live Python; this gate was a GAP sentinel returning its own name, so it could only ever report
 * a mismatch while a correct implementation sat unused beside it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *w20_command_79acbf_unquote_dotenv_value(const char *raw);

static void trace_one(const char *input) {
    WCUP_BEGIN("unquote_dotenv_value");
    char *r = w20_command_79acbf_unquote_dotenv_value(input);
    WCUP_VALSTR(r ? r : "<NULL>");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("unquote_dotenv_value");
    free(r);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s unquote_dotenv_value <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
