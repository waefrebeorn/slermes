/* gate: port__tools_browser_supervisor_py___auto_handle_dialog — traced copy of browser_supervisor_auto_handle_dialog (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void browser_supervisor_auto_handle_dialog(const char *dialog_id, bool accept, const char *prompt_text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s browser_supervisor_auto_handle_dialog <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("browser_supervisor_auto_handle_dialog");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    /* the port takes (dialog_id, accept, prompt_text); the generated harness passed nothing. */
    browser_supervisor_auto_handle_dialog(argv[i], true, "");
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR("void");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("browser_supervisor_auto_handle_dialog");
    }
    return 0;
}
