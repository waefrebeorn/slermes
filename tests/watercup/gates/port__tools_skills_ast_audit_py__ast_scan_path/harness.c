/* gate: port__tools_skills_ast_audit_py__ast_scan_path — GAP sentinel for tools/skills_ast_audit.py:ast_scan_path */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

/* The port exists: cli_tools_skills_ast_audit_ast_scan_path(const char *) in src/tools/skills_ast_audit.c. This gate was a GAP sentinel that
 * echoed the function name, so it measured nothing. One string per case: the
 * argument is handed over untouched, exactly as the C caller receives it. */
char *cli_tools_skills_ast_audit_ast_scan_path(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("ast_scan_path");
    char *out = cli_tools_skills_ast_audit_ast_scan_path(input);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ast_scan_path");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s ast_scan_path <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
