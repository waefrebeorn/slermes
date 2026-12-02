/* gate: port__agent_pet_render_py__kitty_placeholder_rows — traced copy of pet_kitty_placeholder_rows (charptr_simple) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern char * pet_kitty_placeholder_rows(int cols, int rows);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s pet_kitty_placeholder_rows <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("pet_kitty_placeholder_rows");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    /* input is "cols,rows"; a bare number means square (cols == rows). */
    int _c = atoi(argv[i]), _r = _c;
    { const char *_cm = strchr(argv[i], ','); if (_cm) _r = atoi(_cm + 1); }
    char * result = pet_kitty_placeholder_rows(_c, _r);
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("pet_kitty_placeholder_rows");
    }
    return 0;
}
